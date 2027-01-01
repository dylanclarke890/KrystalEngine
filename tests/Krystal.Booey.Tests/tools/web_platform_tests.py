"""Runs web platform reference tests on the new layout pipeline, and on the render tree to compare.

Each test page and the page it must (or mustn't) look like are painted at 800x600 by Krystal.Booey.Tests' hidden
test "WebPlatformTests: reference tests" (tests/WebPlatformTests.cpp), and their pictures compared, within what
the test's <meta name="fuzzy"> allows. That's evidence, not proof: this engine paints both pages, so a bug they
share, or both being blank, passes.

The tests aren't kept here. Point --tests, or the environment variable KRYS_WEB_PLATFORM_TESTS, at a checkout of
https://github.com/web-platform-tests/wpt, or at the copy in a WebKit checkout
(LayoutTests/imported/w3c/web-platform-tests); one in ../WebKit is found without either.

There's no JavaScript, but a script that only scrolls, focuses, removes or restyles elements, or marks where sticky
ones are, is turned into steps the test program takes in its place once the page is laid out: see STEPS.

Left out, and counted: tests with other scripts; those without a reference; and those whose
reference isn't in the checkout. SVG and XHTML files are painted as HTML: an SVG file as an <svg> that fills the
page.

A failure's pictures are saved in the build's golden-output directory as web-platform-tests.<number>.actual.png and
.expected.png. The next run deletes them, so run one at a time.

Usage: python tests/Krystal.Booey.Tests/tools/web_platform_tests.py [-v] [--tests DIR] [--program PATH] PATH...
where each PATH is a file or directory in the checkout, such as svg/text or css/css-multicol. Build
Krystal.Booey.Tests first. The exit code is 1 if any test fails.
"""

import argparse
import collections
import concurrent.futures
import html
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import time

REPOSITORY = pathlib.Path(__file__).resolve().parents[3]
PROGRAM = REPOSITORY / "build/Krystal.Booey.Tests/Debug/Krystal.Booey.Tests.exe"
OUTPUT = REPOSITORY / "build/Krystal.Booey.Tests/golden-output"
WEBKIT_COPY = REPOSITORY.parent / "WebKit/LayoutTests/imported/w3c/web-platform-tests"
TEST_CASE = "WebPlatformTests: reference tests"
# References, and files that aren't tests to run.
NOT_TESTS = re.compile(r"-expected|-ref\.|/reference/|/support/|-print|-manual|/crashtests/")
# How long a process may take over the tests it's given. One that makes progress is started again on the rest.
TIME_LIMIT = 50

# Scripts whose functions the steps stand in for, or that only wait.
KNOWN_SCRIPTS = re.compile(r"(^|/)(ref-rectangle|reftest-wait|rendering-utils)\.js$")
NUMBER = r"[\"']?(-?[\d.]+)[\"']?"
TEXT = r"[\"']([^\"']*)[\"']"
# An element, as steps name it: by a CSS selector.
ELEMENT = r"(@<[^>]*>)"
# What the statements that can be steps look like, and the step for each: its fields are the match's groups. A "-" is
# a side left as it is.
STEPS = [
    (rf"{ELEMENT}\.scrollTop=window\.innerHeight\*(\d+)", lambda e, n: ("scroll", e, "-", str(600 * int(n)))),
    (rf"{ELEMENT}\.scrollTop=(?:@<[^>]*>)\.scrollHeight", lambda e: ("scroll", e, "-", "1000000")),
    (rf"{ELEMENT}\.scrollTop={NUMBER}", lambda e, y: ("scroll", e, "-", y)),
    (rf"{ELEMENT}\.scrollLeft={NUMBER}", lambda e, x: ("scroll", e, x, "-")),
    (rf"{ELEMENT}\.scroll(?:To)?\({NUMBER},{NUMBER}\)", lambda e, x, y: ("scroll", e, x, y)),
    (rf"{ELEMENT}\.scrollIntoView\(\)", lambda e: ("scroll-into-view", e)),
    (rf"{ELEMENT}\.focus\(\)", lambda e: ("focus", e)),
    (rf"{ELEMENT}\.remove\(\)", lambda e: ("remove", e)),
    (rf"{ELEMENT}\.style\.setProperty\({TEXT},{TEXT}\)", lambda e, name, value: ("style", e, name, value)),
    (rf"{ELEMENT}\.style\.(?!webkit)(\w+)={TEXT}",
     lambda e, name, value: ("style", e, re.sub(r"[A-Z]", lambda m: "-" + m.group(0).lower(), name), value)),
    (rf"createIndicatorForStickyElements\({ELEMENT}\)", lambda e: ("mark", e)),
]
# Statements that only lay out, which steps do anyway, or that say the page is ready.
NO_STEP = (rf"{ELEMENT}\.offset(?:Top|Width)|{ELEMENT}\.getBoundingClientRect\(\)|takeScreenshot\(\)"
           rf"|{ELEMENT}\.classList\.remove\([\"']reftest-wait[\"']\)|{ELEMENT}\.className=[\"'][\"']"
           rf"|{ELEMENT}\.removeAttribute\([\"']class[\"']\)")
# What runs the statements once the page is ready.
WRAPPERS = (r"window\.addEventListener\([\"']load[\"'],|(?:window\.)?onload=|requestAnimationFrame\(|async|await"
            r"|waitForAtLeastOneFrame\(\)\.then\(|function\w*\(\)|\(\)=>|,false\)|[(){};]")

Test = collections.namedtuple("Test", "name page url reference reference_url difference pixels relation")
Result = collections.namedtuple("Result", "status difference pixels old_status old_pixels")


def read(path):
    return path.read_text(encoding="utf-8-sig", errors="replace")


def steps_of(text):
    """What the page's scripts do, as steps: tuples of fields. None if that's more than steps can."""
    sources = re.findall(r"<script\b[^>]*\bsrc\s*=\s*[\"']?([^\"'\s>]+)", text)
    if not all(KNOWN_SCRIPTS.search(source) for source in sources) or re.search(r"<\w+:script\b|<script\b[^>]*/>", text):
        return None
    script = ";".join(re.findall(r"<script\b[^>]*>(.*?)</script>", text, re.S))
    script = re.sub(r"/\*.*?\*/|(?<!:)//[^\n]*", "", script, flags=re.S)
    # What the body does once it's loaded: call functions, or the same statements.
    on_load = html.unescape(";".join(a or b for a, b in re.findall(
        r"<body\b[^>]*?\sonload\s*=\s*(?:\"([^\"]*)\"|'([^']*)')", text)))
    called = re.findall(r"\b(\w+)\(\)", on_load) if re.fullmatch(r"(\s*\w+\(\)\s*;?)*", on_load) else []
    script += "" if called else ";" + on_load
    if re.search(r"<\w[^>]*\son\w+\s*=", re.sub(r"<body\b[^>]*>", "", text)):
        return None

    names = {}

    def element(selector):
        return f"@<{selector.replace('>', chr(1))}>"

    script = re.sub(r"document\.getElementById\(\s*[\"']([^\"']+)[\"']\s*\)", lambda m: element(f"[id='{m[1]}']"), script)
    script = re.sub(r"document\.querySelector\(\s*([\"'])(.*?)\1\s*\)", lambda m: element(m[2]), script)
    script = re.sub(r"document\.querySelectorAll\(\s*([\"'])(.*?)\1\s*\)", lambda m: element("all " + m[2]), script)
    script = re.sub(r"document\.(scrollingElement|documentElement)|\bwindow(?=\.scroll)", element(":root"), script)
    script = script.replace("document.body", element("body"))
    # Each in a list, for a loop over one.
    script = re.sub(r"for\s*\(\s*(?:let|const|var)\s+(\w+)\s+of\s+(@<[^>]*>)\s*\)",
                    lambda m: names.setdefault(m[1], m[2]) and "", script)
    script = re.sub(r"(?:(?:let|const|var)\s+)?\b(?<!\.)(\w+)\s*=\s*(@<[^>]*>)\s*;",
                    lambda m: names.setdefault(m[1], m[2]) and "", script)
    # Another name is an element's ID.
    identifiers = set(re.findall(r"\bid\s*=\s*[\"']?([\w-]+)", text))
    script = re.sub(r"(?<![\w.@<'\"-])(\w+)(?=\.(?:scroll|style|offset|focus|remove|className|classList))",
                    lambda m: names.get(m[1]) or (element(f"[id='{m[1]}']") if m[1] in identifiers else m[0]), script)
    # Functions run in the order they're written in, if they're called.
    for name in re.findall(r"\bfunction\s+(\w+)\s*\(\)", script):
        without = re.sub(rf"\bfunction\s+{name}\s*\(\)", "", script)
        if name not in called and not re.search(rf"\b{name}\b", without):
            return None
        script = re.sub(rf"\b{name}\s*\(\)|\b{name}\b", "", without)

    # Spaces only matter in quotes and names.
    script = re.sub(r"(@<[^>]*>|\"[^\"]*\"|'[^']*')|\s+", lambda m: m[1] or "", script)
    steps = []
    position = 0
    while position < len(script):
        rest = script[position:]
        if match := re.match(rf"{WRAPPERS}|{NO_STEP}", rest):
            position += match.end()
            continue
        for pattern, step in STEPS:
            if match := re.match(pattern, rest):
                steps.append([field.removeprefix("@<").removesuffix(">").replace(chr(1), ">") for field in step(*match.groups())])
                position += match.end()
                break
        else:
            return None
    return steps


def page_of(path, root):
    """The HTML to paint for the file at path and the steps to take then, or None if its scripts do more."""
    text = read(path)
    steps = steps_of(text) if re.search(r"<(\w+:)?script\b|<body\b[^>]*\sonload\b", text) else []
    if steps is None:
        return None
    text = re.sub(r"<script\b[^>]*>.*?</script>|(?<=<body)([^>]*)\sonload\s*=\s*(?:\"[^\"]*\"|'[^']*')",
                  lambda m: m[1] or "", text, flags=re.S)
    is_svg = path.suffix == ".svg"
    if is_svg or path.suffix in (".xht", ".xhtml"):
        text = re.sub(r"<\?xml.*?\?>|<!DOCTYPE[^>\[]*(\[.*?\])?\s*>", "", text, flags=re.S)
        text = re.sub(r"<!\[CDATA\[(.*?)\]\]>", r"\1", text, flags=re.S)
        text = re.sub(r"<(\w+:)?(link|meta)\b[^>]*?/>|<(\w+:)?(link|meta|desc)\b[^>]*>.*?</(\w+:)?\4>", "", text,
                      flags=re.S)
        text = re.sub(r"<(/?)(html|h|xhtml|svg|s):", r"<\1", text)
        if not is_svg:
            # XHTML has no quirks mode.
            text = "<!DOCTYPE html>" + text
        if is_svg:
            # HTML has no self-closing syntax for these.
            text = re.sub(r"<(div|p|span|body|style|title)\b([^>]*)/>", r"<\1\2></\1>", text)
    # The engine has no prefixed names; some tests still use this one.
    text = text.replace("-webkit-box-decoration-break", "box-decoration-break")
    # The test program installs Ahem: it would load after the page is painted.
    text = re.sub(r"<link[^>]*ahem\.css[^>]*>", "", text)
    if is_svg and (root_tag := re.search(r"<svg\b[^>]*>", text)):
        tag = root_tag.group(0)
        for side in ("width", "height"):
            if not re.search(rf"\s{side}\s*=", tag):
                tag = f'<svg {side}="100%"{tag[4:]}'
        text = ("<!DOCTYPE html><style>html,body{margin:0;height:100%;overflow:hidden}body>svg{display:block}</style>"
                + text[:root_tag.start()] + tag + text[root_tag.end():])

    # Paths from the server's root are from the checkout's.
    text = re.sub(r"((?:href|src)\s*=\s*[\"']|url\([\"']?)/(?!/)", lambda m: f"{m.group(1)}{root.as_uri()}/", text)

    # WebKit's copies of shared references aren't next to the images they show.
    def located(match):
        name = match.group(2)
        if ":" in name or name.startswith("#") or (path.parent / name).is_file():
            return match.group(0)
        for directory in (path.parent / "support", path.parent, root / "css/support", root / "css/CSS2/support",
                          root / "images"):
            if (found := directory / pathlib.Path(name).name).is_file():
                return match.group(1) + found.as_uri() + match.group(3)
        return match.group(0)

    return re.sub(r"(src\s*=\s*[\"'])([^\"'?]+)([\"'])", located, text), steps


def reference_of(path, root):
    """The first reference of the test at path and whether it's a match or a mismatch, or None."""
    for tag in re.findall(r"<(?:\w+:)?link\b[^>]*>", read(path)):
        relation = re.search(r"rel\s*=\s*[\"']?(match|mismatch)\b", tag)
        href = re.search(r"href\s*=\s*[\"']?([^\"'\s>]+)", tag)
        if relation and href:
            name = href.group(1)
            reference = root / name.lstrip("/") if name.startswith("/") else path.parent / name
            if not reference.is_file():
                # WebKit keeps some only under its own name for them.
                reference = path.with_name(f"{path.stem}-expected{path.suffix}")
            return reference, relation.group(1)
    return None


def fuzziness_of(path):
    """How different pixels may be, and how many may be more different than the least that's noticed."""
    content = re.search(r"name\s*=\s*[\"']?fuzzy[\"']?\s+content\s*=\s*[\"']([^\"']*)", read(path))
    if not content:
        return 0, 0
    parts = re.sub(r"^[^:;=]*:", "", content.group(1)).split(";")
    numbers = [re.findall(r"\d+", part) for part in parts]
    return (int(numbers[0][-1]), int(numbers[1][-1])) if len(numbers) > 1 and all(numbers[:2]) else (0, 0)


def files_in(names, root):
    files = []
    for name in names:
        path = root / name
        if not path.exists():
            sys.exit(f"{name} isn't in {root}")
        files += [path] if path.is_file() else sorted(path.rglob("*"))
    return [file for file in files if file.suffix in (".svg", ".html", ".xht")
            and not NOT_TESTS.search(file.as_posix())]


def prepare(files, root, directory):
    """Writes the pages to paint into directory. Returns the tests, by number, and how many were left out."""
    tests = {}
    left_out = collections.Counter()
    for file in files:
        if not (found := reference_of(file, root)):
            left_out["no reference"] += 1
            continue
        reference, relation = found
        if not reference.is_file():
            left_out["reference missing"] += 1
            continue
        pages = page_of(file, root), page_of(reference, root)
        if None in pages:
            left_out["script"] += 1
            continue
        number = len(tests) + 1
        paths = [directory / f"{number}.{kind}.html" for kind in ("test", "reference")]
        for path, (page, steps) in zip(paths, pages):
            path.write_text(page, encoding="utf-8", newline="\n")
            path.with_suffix(".steps").write_text("".join("\t".join(step) + "\n" for step in steps), encoding="utf-8",
                                                  newline="\n")
        name = file.relative_to(root).as_posix() if file.is_relative_to(root) else str(file)
        tests[number] = Test(name, paths[0], file.as_uri(), paths[1], reference.as_uri(), *fuzziness_of(file), relation)
    return tests, left_out


def run(program, tests, numbers, directory, shard):
    """Runs the tests with these numbers. One that ends the process is marked, and the rest go on without it."""
    results = {}
    crashes = {}
    listing = directory / f"list{shard}.txt"
    log = directory / f"log{shard}.txt"
    environment = dict(os.environ, KRYS_WEB_PLATFORM_TESTS_LIST=str(listing))
    while numbers:
        listing.write_text("".join("\t".join(map(str, (number, *tests[number][1:]))) + "\n" for number in numbers),
                           encoding="utf-8", newline="\n")
        with open(log, "wb") as output:
            try:
                code = subprocess.run([program, TEST_CASE], stdout=output, stderr=subprocess.STDOUT,
                                      stdin=subprocess.DEVNULL, env=environment, timeout=TIME_LIMIT).returncode
            except subprocess.TimeoutExpired:
                code = None
        text = log.read_text(encoding="utf-8", errors="replace")
        for match in re.finditer(r"^(\d+): (ok|FAIL) (\d+) (\d+) old (ok|FAIL) (\d+)$", text, re.M):
            results[int(match.group(1))] = Result(*match.groups()[1:])
        left = [number for number in numbers if number not in results]
        ran_some = len(left) < len(numbers)
        if left and not (ran_some and code in (0, None)):
            results[left[0]] = Result("DIED", "", "", "", "")
            crashes[left[0]] = text[-1500:]
            left = left[1:]
        numbers = left
    return results, crashes


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("paths", nargs="+", metavar="PATH")
    parser.add_argument("--tests", type=pathlib.Path,
                        default=os.environ.get("KRYS_WEB_PLATFORM_TESTS", WEBKIT_COPY), help="the checkout")
    parser.add_argument("--program", type=pathlib.Path, default=PROGRAM, help="the test program")
    parser.add_argument("-v", "--verbose", action="store_true", help="list the tests that pass too")
    options = parser.parse_args()
    root = pathlib.Path(options.tests).resolve()
    if not root.is_dir():
        sys.exit(f"There are no web platform tests at {root}: see --help")
    if not options.program.is_file():
        sys.exit(f"{options.program} isn't built")
    for picture in OUTPUT.glob("web-platform-tests.*.png"):
        picture.unlink()

    start = time.monotonic()
    results = {}
    crashes = {}
    with tempfile.TemporaryDirectory(prefix="krys-wpt-", ignore_cleanup_errors=True) as name:
        directory = pathlib.Path(name)
        tests, left_out = prepare(files_in(options.paths, root), root, directory)
        shards = min(8, max(1, len(tests) // 6))
        with concurrent.futures.ThreadPoolExecutor(shards) as pool:
            for some_results, some_crashes in pool.map(
                    lambda shard: run(options.program, tests, list(tests)[shard::shards], directory, shard),
                    range(shards)):
                results |= some_results
                crashes |= some_crashes

    passed = sum(result.status == "ok" for result in results.values())
    old_passed = sum(result.old_status == "ok" for result in results.values())
    print(f"{len(results)} run in {time.monotonic() - start:.0f}s: {passed} pass (render tree: {old_passed}); "
          f"left out: {dict(left_out) or 'none'}")
    for number, result in sorted(results.items()):
        if result.status == "DIED":
            print(f"DIED {number} {tests[number].name}: {' '.join(crashes[number].split())[-900:]}")
        elif result.status != "ok" or options.verbose:
            print(f"{result.status} {number} {tests[number].name}: {result.pixels} pixels differ (by up to "
                  f"{result.difference}); render tree {result.old_status}, {result.old_pixels}")
    return passed != len(results)


if __name__ == "__main__":
    sys.exit(main())
