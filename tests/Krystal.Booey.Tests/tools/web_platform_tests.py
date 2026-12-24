"""Runs web platform reference tests on the new layout pipeline, and on the render tree to compare.

Each test page and the page it must (or mustn't) look like are painted at 800x600 by Krystal.Booey.Tests' hidden
test "WebPlatformTests: reference tests" (tests/WebPlatformTests.cpp), and their pictures compared, within what
the test's <meta name="fuzzy"> allows. That's evidence, not proof: this engine paints both pages, so a bug they
share, or both being blank, passes.

The tests aren't kept here. Point --tests, or the environment variable KRYS_WEB_PLATFORM_TESTS, at a checkout of
https://github.com/web-platform-tests/wpt, or at the copy in a WebKit checkout
(LayoutTests/imported/w3c/web-platform-tests); one in ../WebKit is found without either.

Left out, and counted: tests with scripts, as there's no JavaScript; those without a reference; and those whose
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

Test = collections.namedtuple("Test", "name page url reference reference_url difference pixels relation")
Result = collections.namedtuple("Result", "status difference pixels old_status old_pixels")


def read(path):
    return path.read_text(encoding="utf-8-sig", errors="replace")


def page_of(path, root):
    """The HTML to paint for the file at path, or None if it has scripts."""
    text = read(path)
    if re.search(r"<(\w+:)?script\b", text):
        return None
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

    return re.sub(r"(src\s*=\s*[\"'])([^\"'?]+)([\"'])", located, text)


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
        for path, page in zip(paths, pages):
            path.write_text(page, encoding="utf-8", newline="\n")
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
