"""Runs WebKit's performance tests for SVG, layout, resizing and layers on the new layout pipeline, and on the render
tree to compare.

    python webkit_performance_tests.py pictures [NAME...]    what each page looks like, next to Chrome's
    python webkit_performance_tests.py time [NAME...]        how long each takes
    python webkit_performance_tests.py list                  the tests there are, and those left out

A NAME is a test's, or the start of some, such as svg- or layout-line. Without one, all of them are run.

The tests aren't kept here, as the drawings among them have licences of their own, some of them the GPL (see
SVG/resources/LICENSES in the checkout); don't commit what this makes of them. Point --tests, or the environment variable KRYS_WEBKIT_PERFORMANCE_TESTS, at
PerformanceTests in a WebKit checkout; one in ../WebKit is found without either. Pages are copied into the build directory without their scripts, with
Liberation Sans as the font they start with, so that Chrome's text matches, and with today's names for what they give
old -webkit- names to. A drawing is put in a page of its own, as a view shows HTML only.

There's no JavaScript, so what a page's script does is turned into steps that Krystal.Booey.Tests' hidden test
"WebKit's performance tests" (tests/WebKitPerformanceTests.cpp) takes in its place. Chrome takes the same ones for its
pictures. Most scripts are translated as they are; SCENES has those that make their own content. Where it makes a
difference to what's measured:

- Making the content isn't timed, only putting it in the page, where the script does both.
- Tests of layers, moving pictures and resizing the window make whole frames, where some scripts only lay out: layers
  aren't made here until there's a frame.

So the times compare the two engines here, and not with WebKit's published ones.

`pictures` checks that a page's features are supported before its times are worth anything. It writes index.html, with
every picture, to the build directory's webkit-performance-tests. Build Krystal.Booey.Tests first: Debug for pictures,
which finds failed assertions too, and Release for times.
"""

import argparse
import collections
import concurrent.futures
import html
import json
import math
import os
import pathlib
import random
import re
import statistics
import subprocess
import sys
import time

REPOSITORY = pathlib.Path(__file__).resolve().parents[3]
BUILD = REPOSITORY / "build/Krystal.Booey.Tests"
OUTPUT = BUILD / "webkit-performance-tests"
WEBKIT_COPY = REPOSITORY.parent / "WebKit/PerformanceTests"
TEST_CASE = "WebKit's performance tests"
VIEW = (1280, 800)
# How long a process may take over one test. A test that takes longer to time has what it did in that counted, and isn't
# timed again.
TIME_LIMITS = {"pictures": 240, "time": 60}

# Tests in the directories below that aren't run, and why.
LEFT_OUT = {
    "SVG/SVG-Text": "its text is in an SVG font, which only WebKit supports",
    "Layout/word-joiner": "its script changes the page's languages in ways there are no steps for",
    "Layout/simple-line-layout-innertext": "it times reading innerText rather than layout",
    "Layout/subtree-detaching": "it times taking a million elements out of the page rather than layout",
}

# What the old names in the pages mean today. Those for flexbox's first drafts do nothing in any browser now.
RENAMED = [
    (r"-webkit-flexbox\b", "flex"),
    (r"display:\s*-webkit-flex\b", "display: flex"),
    (r"-webkit-flex-pack\b", "justify-content"),
    (r"-webkit-flex-align\b", "align-items"),
    (r"-webkit-(flex|columns?|transform|perspective|border-radius|box-shadow|transition|hyphens|shape|clip-path)\b", r"\1"),
]

Scene = collections.namedtuple("Scene", "name path size setup runs")


def modern(text):
    for old, new in RENAMED:
        text = re.sub(old, new, text)
    return text


def css_name(name):
    return re.sub(r"[A-Z]", lambda capital: "-" + capital[0].lower(), name)


def scripts_of(page):
    return "\n".join(re.findall(r"<script[^>]*>(.*?)</script>", page, re.S))


class Translator:
    """Turns a script's function that's timed into steps, as many runs of it as differ."""

    LAYOUT = r"\.(?:offset|client)(?:Left|Top|Width|Height)"

    def __init__(self, script, texts=None):
        self.script = script
        self.texts = dict(texts or {})
        for name, _, value in re.findall(r"var (\w+) = ([\"'])((?:(?!\2)[^\\\n]|\\.)*)\2;", script):
            self.texts.setdefault(name, value.replace("\\n", "\n").replace('\\"', '"').replace("\\'", "'"))
        self.numbers = {name: int(value) for name, value in re.findall(r"var (\w+) = (\d+);", script)}
        self.elements = {"document.body": "body", "target": "#target"}
        for name, selector in re.findall(r"var (\w+) = document\.getElementById\([\"']([\w-]+)[\"']\)", script):
            self.elements[name] = "#" + selector

    def body(self):
        start = re.search(r"function (?:test|runTest)\(\)\s*\{|\brun:\s*function\s*\(\)\s*\{", self.script)
        if not start:
            raise ValueError("no function to time")
        depth = 1
        for end in range(start.end(), len(self.script)):
            depth += {"{": 1, "}": -1}.get(self.script[end], 0)
            if not depth:
                return self.script[start.end() : end]
        raise ValueError("a function that doesn't end")

    def runs(self):
        body = self.body()
        body = re.sub(r"//[^\n]*", "", body)
        # The one loop there is.
        loop = r"for \(let width = (\d+); width >= (\d+); width -= (\d+)\) \{(.*?)\}\s*(?=style)"
        body = re.sub(
            loop,
            lambda m: "".join(
                m[4].replace("`${width}px`", f'"{width}px"') for width in range(int(m[1]), int(m[2]) - 1, -int(m[3]))
            ),
            body,
            flags=re.S,
        )
        count = 2 if re.search(r"\+\+\w+ % 2", body) else 12 if "++fontSize" in body else 1
        return [self.run(body) for _ in range(count)]

    def run(self, body):
        steps = []
        for statement in filter(None, (one.strip() for one in body.split(";"))):
            if re.match(r"var \w+ = document\.getElementById|if \(window\.internals\)|var style = ", statement):
                continue
            steps.append(self.step(statement))
        return steps

    def step(self, statement):
        element = r"(document\.getElementById\([\"'][\w-]+[\"']\)|document\.querySelector\([\"'][^\"']+[\"']\)|document\.body|\w+)"
        if match := re.fullmatch(rf"(?:{element}\.)?style\.(\w+) = (.*)", statement, re.S):
            return ("style", self.selector(match[1] or "target"), css_name(match[2]), self.value(match[3]))
        if match := re.fullmatch(element + self.LAYOUT, statement):
            return ("layout", self.selector(match[1]))
        if match := re.fullmatch(rf"{element}\.media = (.*)", statement):
            return ("attribute", self.selector(match[1]), "media", self.value(match[2]))
        if match := re.fullmatch(rf"{element}\.appendChild\(document\.createTextNode\((\w+)\)\)", statement):
            return ("append-text", self.selector(match[1]), self.texts[match[2]])
        if match := re.fullmatch(rf"{element}\.(?:textContent|innerText) = (.*)", statement):
            return ("text", self.selector(match[1]), self.value(match[2]))
        raise ValueError(f"can't translate: {statement[:80]}")

    def selector(self, element):
        if match := re.match(r"document\.getElementById\([\"']([\w-]+)", element):
            return "#" + match[1]
        if match := re.match(r"document\.querySelector\([\"']([^\"']+)", element):
            return match[1]
        return self.elements[element]

    def value(self, value):
        if match := re.fullmatch(r"\+\+(\w+) % 2 \?\s*[\"']([^\"']*)[\"']\s*:\s*[\"']([^\"']*)[\"']", value):
            self.numbers[match[1]] += 1
            return match[2] if self.numbers[match[1]] % 2 else match[3]
        if match := re.fullmatch(r"\+\+(\w+) \+ [\"'](\w+)[\"']", value):
            self.numbers[match[1]] += 1
            return f"{self.numbers[match[1]]}{match[2]}"
        if match := re.fullmatch(r"[\"']([^\"']*)[\"']", value):
            return modern(match[1])
        if value in self.texts:
            return self.texts[value]
        raise ValueError(f"can't translate the value: {value[:80]}")


class Maker:
    """Makes the scenes, and the pages they need, from the checkout."""

    def __init__(self, tests):
        self.tests = tests
        self.pages = OUTPUT / "pages"
        self.scenes = {}
        self.failures = {}

    def read(self, path):
        return (self.tests / path).read_text(encoding="utf-8", errors="replace")

    def write(self, name, text, base):
        """The page `text`, without its scripts, as if it were in the checkout's directory `base`."""
        text = re.sub(r"<script[^>]*>.*?</script>", "", text, flags=re.S)
        # Comments go too, so that the doctype comes first.
        text = modern(re.sub(r"^\s*<!--.*?-->\s*", "", text, flags=re.S))
        directory = html.escape((self.tests / base).as_uri()) + "/"
        place = re.search(r"<head[^>]*>|<html[^>]*>|<!doctype[^>]*>", text, re.I)
        at = place.end() if place else 0
        start = f'<meta charset="utf-8"><base href="{directory}"><style>html {{ font-family: "Liberation Sans" }}</style>'
        text = text[:at] + start + text[at:]
        self.pages.mkdir(parents=True, exist_ok=True)
        path = self.pages / f"{name}.html"
        path.write_text(text, encoding="utf-8", newline="\n")
        return path

    def add(self, name, path, setup=(), runs=(), size=VIEW):
        self.scenes[name] = Scene(name, pathlib.Path(path), size, list(setup), [list(run) for run in runs])

    def make(self):
        self.drawings()
        self.moving_drawings()
        self.translated()
        self.floats()
        self.tables()
        self.layers()
        self.others()
        return self.scenes

    def drawings(self):
        """Opens each drawing, and shows it as an image that's zoomed into and out of, as RenderAnimator.js does."""
        for file in sorted((self.tests / "SVG").glob("*.html")):
            page = file.read_text(encoding="utf-8", errors="replace")
            if match := re.search(r"measurePageLoadTime\(\{path: \"(resources/\w+\.svg)\"", page):
                drawing = self.read(f"SVG/{match[1]}")
                name = f"svg-{file.stem}"
                self.add(name, self.write(name, self.page_of(drawing), "SVG/resources"), [("picture",)])
        for name, width, height in (("Worldcup", 1091, 550), ("UnderTheSee", 1280, 800)):
            page = self.read(f"SVG/{name}Benchmark.html")
            # Shown from the start, rather than once it has loaded: the render tree never shows it then.
            page = page.replace("</head>", "<style>.Benchmark { visibility: visible !important }</style></head>")
            self.add(f"svg-zoom-{name}", self.write(f"svg-zoom-{name}", page, "SVG"), [], self.zooms(width, height))

    @staticmethod
    def page_of(drawing):
        """A page that the drawing fills, with the entities its document type gives it, which HTML hasn't got."""
        for name, value in re.findall(r"<!ENTITY\s+([\w.-]+)\s+[\"']([^\"']*)[\"']", drawing):
            drawing = drawing.replace(f"&{name};", value)
        drawing = drawing[re.search(r"<svg\b", drawing).start() :]
        # HTML leaves an element it doesn't know open in a foreignObject, even one that closes itself.
        drawing = re.sub(r"<([\w.-]+:[\w.-]+)([^<>]*)/>", r"<\1\2></\1>", drawing)
        style = "html, body { height: 100%; margin: 0 } body > svg { display: block }"
        return f"<!DOCTYPE html><html><head><style>{style}</style></head><body>{drawing}</body></html>"

    @staticmethod
    def zooms(width, height):
        moves = [
            ((0, 0), 0.7, 1),
            ((-500, -300), 12, 0.5),
            ((100, -200), 0.1, 0.5),
            ((-100, -300), 5, 0.2),
            ((0, 0), 0.7, 0.5),
        ]
        runs = []
        at = None
        for number, (offset, zoom, share) in enumerate(moves):
            size = (width * zoom, height * zoom)
            to = [(VIEW[side] - size[side]) / 2 - offset[side] * zoom for side in (0, 1)] + list(size)
            at = at or to
            while True:
                left, top, across, _ = at
                runs.append(
                    [
                        ("style", ".Benchmark", "width", f"{across:.4f}px"),
                        ("style", ".Benchmark", "left", f"{left:.4f}px"),
                        ("style", ".Benchmark", "top", f"{top:.4f}px"),
                        ("frame",),
                    ]
                )
                if max(abs(one - other) for one, other in zip(at, to)) < 0.1:
                    break
                at = [one + (other - one) * share for one, other in zip(at, to)]
            if number in (0, 1, 3):
                runs[-1].append(("picture",))
        return runs

    def moving_drawings(self):
        page = self.read("SVG/SvgCubics.html")
        # The dunes' outlines, which are moved along.
        dunes = re.findall(r"(dune\d)\.setAttribute\('d', 'M' \+ \w+ \+ ',' \+ \w+ \+ '([^']+)'", page)
        self.add("svg-SvgCubics", self.write("svg-SvgCubics", page, "SVG"), [], self.cubics(dict(dunes)))

        page = self.read("SVG/SvgNestedUse.html")
        runs = []
        for frame in range(20):
            scale = abs(frame % 20 - 10) / 10
            runs.append(
                [
                    ("text", "#FPS", f"{60 + frame / 100:.2f}"),
                    ("attribute", "#unit", "transform", f"scale({scale:g})"),
                    ("frame",),
                ]
            )
        runs[4].append(("picture",))
        self.add("svg-SvgNestedUse", self.write("svg-SvgNestedUse", page, "SVG"), [("picture",)], runs)

        page = self.read("SVG/SvgHitTesting.html")
        run = [("hit-test", "600", "400", "6000")]
        self.add("svg-SvgHitTesting", self.write("svg-SvgHitTesting", page, "SVG"), [("picture",)], [run])

    @staticmethod
    def cubics(dunes):
        runs = []
        for t in range(120):
            wave = math.sin(0.05 * t)
            turn = 0.05 * t * 180 / 3.14159
            run = []

            def put(name, **attributes):
                for attribute, value in attributes.items():
                    run.append(("attribute", "#" + name, attribute.replace("_", "-"), str(value)))

            put("tiger1", transform=f"translate(230,330) rotate({-turn}) translate(-50,-50)")
            clips = ((2.0, 0), (2.3, 40), (1.8, 25), (2.1, 50), (2.5, 50), (1.9, 30))
            for number, (speed, start) in enumerate(clips, 1):
                put(f"clip{number}", cy=200 - speed * (t + start) % 200 - 60)
            colour = math.floor(wave * 128 + 0.5) + 120
            put("tiger2", stroke_width=3, stroke=f"rgb({colour},{colour},128)")
            put("tiger2", transform="translate(530,330) rotate(0) translate(-50,-50)")
            put("tiger3", transform=f"translate(830,330) rotate(0) scale({wave * 0.4 + 1}) translate(-50,-50)")
            put("tiger4", opacity=0.6 + 0.2 * wave, transform="translate(360,100)")
            put("tiger5", stroke_width=10 + 9 * wave, transform="translate(630,100)")
            for name, y, angle in (("tiger6", 330, turn), ("tiger7", 130, turn), ("tiger8", 230, -turn)):
                put(name, transform=f"scale(0.5) translate(150,{y}) rotate({angle}) translate(-50,-50)")
            put("dune1", stroke_dashoffset=40 + 40 * wave)
            put("dune2", stroke_dashoffset=40 + 40 * wave, d=f"M{-240 + 40 * wave},{230 + 694}{dunes['dune2']}")
            put("dune3", d=f"M{110 + 160 + 40 * wave},{255 + 694}{dunes['dune3']}")
            put("dune3", stroke_dasharray=f"10 {50 + 40 * wave}")
            put("dune4", d=f"M{160 + 40 * wave},{355 + 694}{dunes['dune4']}")
            run.append(("text", "#textPath", f"text on a path! {t}      " * 25))
            run.append(("frame",))
            if t in (0, 10):
                run.append(("picture",))
            runs.append(run)
        return runs

    def translated(self):
        ideographs = [chr(0x4E00 + index) for index in range(10000)]
        texts = {
            "ComplexLongUnique": "e\u0300" + "".join(one + "\u0300" for one in ideographs),
            "system-ui": "".join(ideographs),
        }
        files = sorted((self.tests / "Layout").glob("*.html")) + sorted((self.tests / "Layout/TextWrap").glob("*.html"))
        for file in files:
            path = file.relative_to(self.tests).with_suffix("").as_posix()
            page = file.read_text(encoding="utf-8", errors="replace")
            script = scripts_of(page)
            by_hand = r"TestFunction\(|measurePageLoadTime|randomTextGenerator|createElement\(\"grid\"\)"
            if path in LEFT_OUT or re.search(by_hand, script):
                continue
            name = f"layout-{file.stem}"
            try:
                runs = Translator(script, {"s": texts[file.stem]} if file.stem in texts else None).runs()
            except (ValueError, KeyError) as error:
                self.failures[path] = str(error)
                continue
            if file.stem == "inline-layout-no-text":
                boxes = '<span><div class="inlineBlock"></div></span>' * 40000
                page = re.sub(r"(<div id=\"target\"[^>]*>)", lambda match: match[1] + boxes, page)
            elif file.stem == "flexbox-percent-height-cross-size-caching":
                page = page.replace('id="column">', 'id="column">' + "<div>a</div>" * 5000)
            self.add(name, self.write(name, page, file.parent.relative_to(self.tests)), [], self.with_pictures(runs))

    @staticmethod
    def with_pictures(runs):
        """The runs, with a picture after the first layout and the last one that shows something."""
        shown = []
        for run in runs[:2]:
            hidden = next((at for at, step in enumerate(run) if step[0] == "style" and step[2:] == ("display", "none")), len(run))
            shown += [(run, at + 1) for at, step in enumerate(run[:hidden]) if step[0] == "layout"]
        for run, at in reversed(shown[:1] + shown[-1:] if len(shown) > 1 else shown):
            run.insert(at, ("picture",))
        return runs

    def floats(self):
        for file in sorted((self.tests / "Layout").glob("floats_*.html")):
            page = file.read_text(encoding="utf-8")
            width, height, nested, count = map(int, re.search(r"Function\((\d+), (\d+), (\d+), (\d+)\)", page).groups())
            parts = ['<div class="container">']
            for y in range(height):
                parts += [f'<div class="float" id="float{x}_{y}"></div>' for x in range(width)]
                # Only the first row has them: the script counts them down as it goes.
                levels = nested if y == 0 else 0
                parts.append('<div class="nested">' * levels + "</div>" * levels + '<div class="float-end"></div>')
            page = page.replace("</body>", "".join(parts) + "</div></body>")
            chosen = random.Random(1)
            big = set()
            run = [("style", ".container", "display", "block")]
            for _ in range(count):
                one = f"#float{chosen.randrange(width)}_{chosen.randrange(height)}"
                big ^= {one}
                run += [("attribute", one, "class", "float big" if one in big else "float"), ("layout", ".container")]
            run.append(("picture",))
            run += [("attribute", one, "class", "float") for one in sorted(big)]
            run.append(("style", ".container", "display", "none"))
            name = f"layout-{file.stem}"
            self.add(name, self.write(name, page, "Layout"), [], [run])

    @staticmethod
    def put_in(selector, *after):
        """What takes the element out of the page, and then the run that puts it back in."""
        return [("detach", selector)], [[("attach",), *after, ("detach", selector)]]

    def tables(self):
        for file in sorted((self.tests / "Layout").glob("large-table-*.html")):
            page = file.read_text(encoding="utf-8")
            width, height, span = map(int, re.search(r"TestFunction\((\d+), (\d+), (\d+)\)", page).groups())
            row = "<tr>" + "<td></td>" * width + "</tr>"
            first = f'<tr>{"<td></td>" * 10}<td colspan="{span}"></td>{"<td></td>" * (width - 11)}</tr>' if span else row
            page = page.replace("</body>", f'<table class="table">{first}{row * (height - 1)}</table></body>')
            name = f"layout-{file.stem}"
            setup, runs = self.put_in("table", ("layout", "table"), ("picture",))
            self.add(name, self.write(name, page, "Layout"), setup, runs)

    def layers(self):
        for name in ("layers_overlap_2d", "layers_overlap_3d"):
            page = self.read(f"Layout/{name}.html")
            box = '<div class="container"><div class="box"></div></div>'
            first = box.replace('"box"', '"box composited"') if name.endswith("2d") else box
            page = page.replace("</body>", f'<div id="all">{first}{box * 4999}</div></body>')
            setup, runs = self.put_in("#all", ("frame",), ("picture",))
            self.add(f"layers-{name}", self.write(f"layers-{name}", page, "Layout"), setup, runs)

        page = self.read("Paint/lots-of-self-painting-layers.html")
        text = re.search(r'LOREM_IPSUM = "([^"]+)"', page)[1]
        chosen = random.Random(1)
        items = []
        for _ in range(10000):
            start = chosen.randrange(100)
            items.append(f'<div class="listItem">{text[start : start + chosen.randrange(200) + 150]}</div>')
        page = page.replace('<div id="listContainer">', '<div id="listContainer">' + "".join(items))
        runs = [[("style", "#listContainer > :first-child", "height", f"{height}px"), ("frame",)] for height in range(100)]
        runs[0].append(("picture",))
        runs[60].append(("picture",))
        self.add("layers-lots-of-self-painting-layers", self.write("layers-lots-of-self-painting-layers", page, "Paint"), [], runs)

    def others(self):
        path = self.write("resize-window", self.read("Parser/resources/html5.html"), "Parser/resources")
        turn = [("resize", "800", "1280"), ("frame",), ("picture",), ("resize", "1280", "800"), ("frame",), ("picture",)]
        self.add("resize-window", path, [], [turn])

        # The script's own text, five thousand words that count up from AAAAAAAAAA.
        page = re.sub(r"(<div id=\"target\"[^>]*>)", r"\1<p></p>", self.read("Layout/chapter-reflow-once-random.html"))
        letters = "".join(chr(code) for code in range(65, 124))
        number = 0
        runs = []
        for _ in range(6):
            words = []
            for _ in range(5000):
                first, second = number % len(letters), number // len(letters)
                words.append(letters[first] + letters[second % len(letters)] + letters[second // len(letters)] + "A" * 7)
                number += 1
            run = [("text", "#target p", " ".join(words)), ("style", "#target", "display", "block")]
            run += [("style", "#target", "width", "280px"), ("layout", "#target")]
            runs.append(run + [("style", "#target", "display", "none")])
        name = "layout-chapter-reflow-once-random"
        self.add(name, self.write(name, page, "Layout"), [], self.with_pictures(runs))

        page = self.read("Layout/auto-masonry-1000-columns-10000-items.html")
        # What masonry is called now.
        page = page.replace("display: grid;", "display: grid-lanes;").replace("grid-template-rows: masonry;", "")
        items = "".join(f"<div>{index}</div>" for index in range(10000))
        page = page.replace('<div id="testGrid">', f'<div id="testGrid"><grid>{items}</grid>')
        setup, runs = self.put_in("grid", ("layout", "body"), ("picture",))
        runs[0].append(("layout", "body"))
        name = "layout-auto-masonry-1000-columns-10000-items"
        self.add(name, self.write(name, page, "Layout"), setup, runs)

        # These are only opened: as a page of their own, rather than one written into a frame.
        for name, size in (("many-columns", (1600, 800)), ("nested", (800, 600))):
            page = self.read(f"Layout/Multicol/resources/multicol-content-{name}.html")
            path = self.write(f"layout-multicol-{name}", page, "Layout/Multicol/resources")
            self.add(f"layout-multicol-{name}", path, [("picture",)], size=size)
        for width in (800, 600, 400):
            page = self.read(f"Layout/Shapes/resources/RegionsShapesContentNoRegionsWidth{width}.html")
            path = self.write(f"layout-shapes-{width}", page, "Layout/Shapes/resources")
            self.add(f"layout-shapes-{width}", path, [("picture",)], size=(width, 600))
        fallback = self.read("Layout/resources/font-fallback.html")
        fallback = re.sub(r"<script>\s*if \(window.*?</script>", "", fallback, flags=re.S)
        characters = "".join(f"&#x{code:x};" for code in range(12380, 40908))
        fallback = fallback.replace("</body>", characters + "</body>") if "</body>" in fallback else fallback + characters
        self.add("layout-font-fallback", self.write("layout-font-fallback", fallback, "Layout/resources"), [("picture",)])
        fallback = self.read("Layout/resources/font-fallback-2.html")
        self.add("layout-font-fallback-2", self.write("layout-font-fallback-2", fallback, "Layout/resources"), [("picture",)])

        self.shapes()
        self.font_families()

    def shapes(self):
        script = self.read("Layout/Shapes/resources/shapes.js")
        text = re.search(r'innerHTML = "(.*?)";', script, re.S)[1].replace("\\\n", "")
        for file in sorted((self.tests / "Layout/Shapes").glob("ShapeOutside*.html")):
            page = file.read_text(encoding="utf-8")
            properties = dict(re.findall(r"(\w+): \"([^\"]+)\"", page))
            style = "; ".join(f"{modern(css_name('-' + key if key.startswith('webkit') else key))}: {value}" for key, value in properties.items())
            box = f'<div class="floatingObject" style="float: left; {html.escape(style)}"></div>'
            content = f'<div class="testBox">{(box + f"""<p class="contentParagraph">{text}</p>""") * 1000}</div>'
            setup, runs = self.put_in(".testBox", ("layout", "body"), ("picture",))
            name = f"layout-{file.stem}"
            self.add(name, self.write(name, page.replace("</body>", content + "</body>"), "Layout/Shapes"), setup, runs)

    def font_families(self):
        page = self.read("Layout/resources/font-fallback-font-family.html")
        fonts = re.search(r'fonts\s*=\s*"([^"]*)"', page)[1].split(";")
        spans = "".join(
            f'<span style="font-size: 72px; font-family: &quot;{html.escape(font)}&quot;, serif">mmmmmmmmmmlli</span> '
            for font in fonts
        )
        page = re.sub(r"(id=[\"']?test[\"']?[^>]*>)", lambda match: match[1] + spans, page, count=1)
        name = "layout-font-fallback-font-family"
        self.add(name, self.write(name, page, "Layout/resources"), [("picture",)])


def listing_of(scene, engine, pictures):
    lines = [("engine", engine), ("output", OUTPUT.as_posix())] + [("pictures",)] * pictures
    lines.append(("scene", scene.name, scene.path.as_posix(), *map(str, scene.size)))
    lines += scene.setup
    for run in for_pictures(scene) if pictures else scene.runs:
        lines += [("run",), *run]
    return "\n".join("\t".join(" ".join(field.splitlines()) for field in line) for line in lines) + "\n"


def for_pictures(scene):
    """The scene's runs, up to its last picture."""
    last = max((at for at, run in enumerate(scene.runs) if ("picture",) in run), default=-1)
    return scene.runs[: last + 1]


def run_scene(program, scene, engine, pictures):
    """What the test program prints about the scene, as fields, and what went wrong if anything did."""
    limit = TIME_LIMITS["pictures" if pictures else "time"]
    listing = OUTPUT / f"{scene.name}.{engine}.txt"
    listing.write_text(listing_of(scene, engine, pictures), encoding="utf-8", newline="\n")
    environment = dict(os.environ, KRYS_WEBKIT_PERFORMANCE_TESTS_LIST=str(listing))
    try:
        done = subprocess.run(
            [str(program), TEST_CASE],
            env=environment,
            capture_output=True,
            stdin=subprocess.DEVNULL,
            timeout=limit,
        )
        output, code = done.stdout + done.stderr, done.returncode
        failure = "" if code == 0 else f"exit code {code}"
    except subprocess.TimeoutExpired as expired:
        output, failure = (expired.stdout or b"") + (expired.stderr or b""), f"took over {limit} seconds"
    text = output.decode("utf-8", "replace")
    if failure:
        (OUTPUT / f"{scene.name}.{engine}.log").write_text(text, encoding="utf-8")
        found = re.search(r"Assertion failed.*|FAILED:.*(?:\n.+){0,4}|unexpected exception.*", text)
        failure += ": " + " ".join(found[0].split())[:200] if found else ""
    return [line.split("\t") for line in text.splitlines() if line.startswith(("picture\t", "time\t"))], failure


def chrome_steps(step):
    """The step, in JavaScript."""
    action, *values = step
    one = f"document.querySelector({json.dumps(values[0])})" if values else ""
    rest = [json.dumps(value) for value in values[1:]]
    if action == "style":
        return f"{one}.style.setProperty({rest[0]}, {rest[1]})"
    if action == "attribute":
        return f"{one}.setAttribute({rest[0]}, {rest[1]})"
    if action == "text":
        return f"{one}.textContent = {rest[0]}"
    if action == "append-text":
        return f"{one}.append({rest[0]})"
    if action == "detach":
        return f"window.detached = {one}, window.detachedFrom = detached.parentNode, detached.remove()"
    if action == "attach":
        return "detachedFrom.append(detached)"
    return ""


def font_faces():
    faces = []
    for name, weight, style in (("Regular", 400, "normal"), ("Bold", 700, "normal"), ("Italic", 400, "italic"), ("BoldItalic", 700, "italic")):
        file = REPOSITORY / f"third-party/liberation-fonts/LiberationSans-{name}.ttf"
        faces.append(
            f'@font-face {{ font-family: "Liberation Sans"; src: url("{file.as_uri()}"); font-weight: {weight}; font-style: {style} }}'
        )
    return " ".join(faces)


def chrome_pictures(path, scene):
    sys.path.insert(0, str(REPOSITORY / "tools/golden"))
    import cdp

    chrome = cdp.Chrome(path, *scene.size, hide_scrollbars=False)
    try:
        # The drawings have scripts of their own, which can't run here.
        chrome.call("Emulation.setScriptExecutionDisabled", value=True)
        chrome.load(scene.path.as_uri())
        # The view has the font installed.
        chrome.evaluate(f"document.head.insertAdjacentHTML('beforeend', {json.dumps('<style>' + font_faces() + '</style>')})")
        chrome.call("Page.captureScreenshot", format="png")
        time.sleep(0.3)
        number = 0
        for step in scene.setup + [step for run in for_pictures(scene) for step in run]:
            if step[0] == "resize":
                size = {"width": int(step[1]), "height": int(step[2])}
                chrome.call("Emulation.setDeviceMetricsOverride", **size, deviceScaleFactor=1, mobile=False)
            elif step[0] == "picture":
                number += 1
                (OUTPUT / f"{scene.name}.{number}.chrome.png").write_bytes(chrome.screenshot())
            elif script := chrome_steps(step):
                chrome.evaluate(f"void ({script})")
        return ""
    except (RuntimeError, OSError) as error:
        return f"Chrome: {str(error)[:200]}"
    finally:
        chrome.close()


def take_pictures(scenes, program, chrome, jobs):
    for scene in scenes:
        for old in OUTPUT.glob(f"{scene.name}.*"):
            old.unlink()

    def take(scene):
        failures = [chrome_pictures(chrome, scene)]
        results = {}
        for engine in ("old", "new"):
            lines, failure = run_scene(program, scene, engine, True)
            failures.append(failure and f"{engine}: {failure}")
            for _, _, number, _, *compared in lines:
                for other, over, mean in zip(*[iter(compared)] * 3):
                    results.setdefault(int(number), {})[f"{engine}-{other}"] = f"{over} ({float(mean):.2f})"
        return scene, results, [failure for failure in failures if failure]

    print(f"{'':56}{'new against old':>20}{'new against Chrome':>22}{'old against Chrome':>22}")
    print("Pixels that differ (and how much a pixel does on average)")
    done = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        for scene, results, failures in pool.map(take, scenes):
            done.append((scene, results, failures))
            for number, result in sorted(results.items()):
                values = [result.get(key, "-") for key in ("new-old", "new-chrome", "old-chrome")]
                print(f"{scene.name[:50] + f' {number}':56}{values[0]:>20}{values[1]:>22}{values[2]:>22}")
            for failure in failures:
                print(f"{scene.name}: FAILED {failure}")
            sys.stdout.flush()
    write_index(done)
    return any(failures for _, _, failures in done)


def write_index(done):
    parts = [
        "<!DOCTYPE html><meta charset=utf-8><title>WebKit's performance tests</title>",
        "<style>body { font: 14px sans-serif } div { display: flex; gap: 8px; margin-bottom: 24px }",
        "figure { margin: 0; flex: 1 } img { width: 100%; border: 1px solid #aaa }</style>",
    ]
    for scene, results, failures in done:
        parts.append(f"<h3>{scene.name}</h3>" + "".join(f"<p>{html.escape(failure)}</p>" for failure in failures))
        for number in sorted(results):
            pictures = "".join(
                f"<figure><figcaption>{kind} {results[number].get(f'{kind}-chrome', '')}</figcaption>"
                f'<img loading=lazy src="{scene.name}.{number}.{kind}.png"></figure>'
                for kind in ("new", "old", "chrome")
            )
            parts.append(f"<div>{pictures}</div>")
    (OUTPUT / "index.html").write_text("\n".join(parts), encoding="utf-8")


def take_times(scenes, programs, rounds):
    """Times each scene in turn in every one of `programs`: names, and each one's engine and program."""
    failed = False
    names = list(programs)
    print("Milliseconds: the median, and how many times the old's")
    print(f"{'':62}" + "".join(f"{name:>20}" for name in names))
    for scene in scenes:
        costs = {name: collections.OrderedDict() for name in names}
        failures = set()
        for turn in range(rounds):
            # The other way round each time, so that none is always first.
            for name in names[:: -1 if turn % 2 else 1]:
                if name in failures:
                    continue
                engine, program = programs[name]
                lines, failure = run_scene(program, scene, engine, False)
                if failure:
                    failed = True
                    failures.add(name)
                    print(f"{scene.name}: FAILED {name}: {failure}")
                for _, _, what, cost in lines:
                    costs[name].setdefault(what, []).append(float(cost))
        for what in costs[names[0]]:
            medians = [statistics.median(costs[name].get(what, [math.nan])) for name in names]
            cells = [f"{medians[0]:.2f}"]
            cells += [f"{median:.2f} ({median / medians[0]:.2f}x)" if medians[0] else f"{median:.2f}" for median in medians[1:]]
            print(f"{scene.name[:48] + ' ' + what:62}" + "".join(f"{cell:>20}" for cell in cells))
        sys.stdout.flush()
    return failed


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("action", choices=("pictures", "time", "list"))
    parser.add_argument("names", nargs="*", metavar="NAME")
    parser.add_argument("--tests", type=pathlib.Path, help="PerformanceTests in a WebKit checkout")
    parser.add_argument("--program", type=pathlib.Path, help="the Krystal.Booey.Tests to run")
    parser.add_argument("--new-program", type=pathlib.Path, help="one to time the new pipeline in, if it isn't the same")
    parser.add_argument("--rounds", type=int, default=3, help="how many times over each test is timed")
    parser.add_argument("--jobs", type=int, default=4, help="how many tests' pictures are painted at once")
    parser.add_argument("--chrome", type=pathlib.Path, default=pathlib.Path(r"C:\Program Files\Google\Chrome\Application\chrome.exe"))
    arguments = parser.parse_args()

    tests = arguments.tests or pathlib.Path(os.environ.get("KRYS_WEBKIT_PERFORMANCE_TESTS", WEBKIT_COPY))
    if not (tests / "SVG/resources").is_dir():
        sys.exit(f"No WebKit performance tests in {tests}: see --tests.")
    OUTPUT.mkdir(parents=True, exist_ok=True)
    maker = Maker(tests.resolve())
    scenes = maker.make()
    chosen = [scene for name, scene in scenes.items() if not arguments.names or name.startswith(tuple(arguments.names))]
    if arguments.action == "list":
        for scene in chosen:
            print(f"{scene.name}: {len(scene.runs)} runs")
        for path, reason in {**LEFT_OUT, **maker.failures}.items():
            print(f"left out: {path}: {reason}")
        return 0
    if not chosen:
        sys.exit("No tests have those names: see list.")
    configuration = "Debug" if arguments.action == "pictures" else "Release"
    program = arguments.program or BUILD / configuration / "Krystal.Booey.Tests.exe"
    if not program.exists():
        sys.exit(f"{program} isn't built.")
    if arguments.action == "pictures":
        return take_pictures(chosen, program, arguments.chrome, arguments.jobs)
    programs = {"old": ("old", program), "new": ("new", arguments.new_program or program)}
    return take_times(chosen, programs, arguments.rounds)


if __name__ == "__main__":
    sys.exit(main())
