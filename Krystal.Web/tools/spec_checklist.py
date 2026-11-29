"""Generates a review checklist of a specification's algorithms, for checking Krystal.Web against it.

Each section of the specification becomes a heading with a status line, and each algorithm in it a checkbox with
its steps beneath, labelled as the code's step comments are (`1.`, `1a.`, `1a.i.`, `1a.i.A.`). Regenerating
keeps each section's status line, each algorithm's checkbox and the `>` note lines under it, matched by anchor.

HTML is too large for one checklist, so it gets one per page of its multipage edition (Krystal.Web/docs/specs/html/<page>.md,
paged by the specification's fragment-links.json), with an index in Krystal.Web/docs/specs/HTML.md.

Usage, from the repository root:
  python Krystal.Web/tools/spec_checklist.py dom              # Krystal.Web/docs/specs/DOM.md from https://dom.spec.whatwg.org/
  python Krystal.Web/tools/spec_checklist.py infra html
  python Krystal.Web/tools/spec_checklist.py css-cascade-5    # Krystal.Web/docs/specs/css/css-cascade-5.md from the editor's draft
  python Krystal.Web/tools/spec_checklist.py dom --html saved.html   # from a saved copy instead of fetching
  python Krystal.Web/tools/spec_checklist.py html --html saved.html --fragment-links fragment-links.json
"""

import argparse
import dataclasses
import datetime
import html
import html.parser
import json
import pathlib
import re
import sys
import urllib.parse
import urllib.request

REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]


@dataclasses.dataclass(frozen=True)
class Spec:
    """A specification: where it's published, where its checklist goes, and the URL prefixes that link to it."""

    name: str
    title: str
    url: str
    output: pathlib.Path
    link_prefixes: tuple[str, ...]
    # Whether it has a checklist per page of its multipage edition, under page_dir, with an index in output.
    paged: bool = False
    # Where to fetch it from, when url is ReSpec source that's only given its ids in a browser: W3C's spec
    # generator renders it.
    rendered_url: str = ""

    @property
    def tag(self) -> str:
        """The prefix of the Catch tags that name its algorithms, as in `[dom:concept-node-pre-insert]`."""
        return self.name

    @property
    def page_dir(self) -> pathlib.Path:
        """Where a paged specification's checklists go: Krystal.Web/docs/specs/<name>/."""
        return self.output.parent / self.name

    def Checklists(self) -> list[pathlib.Path]:
        """Its checklists, in the specification's order: the pages listed in its index, or its one checklist."""
        if not self.paged:
            return [self.output]
        if not self.output.exists():
            return []
        index = self.output.read_text(encoding="utf-8-sig")
        return [self.page_dir / f"{page}.md" for page in re.findall(rf"\]\({self.name}/([^)]+)\.md\)", index)]


# The specifications named by a short name of their own, rather than a CSS module's.
NAMED_SPECS = {
    "dom": Spec("dom", "DOM", "https://dom.spec.whatwg.org/", REPO_ROOT / "Krystal.Web/docs/specs/DOM.md",
                ("https://dom.spec.whatwg.org/",)),
    "infra": Spec("infra", "Infra", "https://infra.spec.whatwg.org/", REPO_ROOT / "Krystal.Web/docs/specs/INFRA.md",
                  ("https://infra.spec.whatwg.org/",)),
    "html": Spec("html", "HTML", "https://html.spec.whatwg.org/", REPO_ROOT / "Krystal.Web/docs/specs/HTML.md",
                 ("https://html.spec.whatwg.org/",), paged=True),
    "selection-api": Spec("selection-api", "Selection API", "https://w3c.github.io/selection-api/",
                          REPO_ROOT / "Krystal.Web/docs/specs/SELECTION-API.md",
                          ("https://w3c.github.io/selection-api/", "https://www.w3.org/TR/selection-api/"),
                          rendered_url="https://www.w3.org/publications/spec-generator/?type=respec&url="
                                       "https://w3c.github.io/selection-api/"),
    "clipboard-apis": Spec("clipboard-apis", "Clipboard API and events", "https://w3c.github.io/clipboard-apis/",
                           REPO_ROOT / "Krystal.Web/docs/specs/CLIPBOARD-APIS.md",
                           ("https://w3c.github.io/clipboard-apis/", "https://www.w3.org/TR/clipboard-apis/")),
    "fileapi": Spec("fileapi", "File API", "https://w3c.github.io/FileAPI/", REPO_ROOT / "Krystal.Web/docs/specs/FILEAPI.md",
                    ("https://w3c.github.io/FileAPI/", "https://www.w3.org/TR/FileAPI/")),
}


def GetSpec(name: str) -> Spec:
    """The specification called @p name: a named one (`dom`, `selection-api`), or a CSS module by its short name (`css-cascade-5`)."""
    if name in NAMED_SPECS:
        return NAMED_SPECS[name]
    if re.fullmatch(r"(css|selectors|mediaqueries|cssom|compositing|filter-effects|motion|fill-stroke|"
                    r"scroll-animations|web-animations|resize-observer|pointerevents|uievents|geometry)[a-z0-9-]*", name):
        unversioned = re.sub(r"-\d+$", "", name)
        return Spec(name, name, f"https://drafts.csswg.org/{name}/", REPO_ROOT / f"Krystal.Web/docs/specs/css/{name}.md",
                    (f"https://drafts.csswg.org/{name}/", f"https://drafts.csswg.org/{unversioned}/",
                     f"https://www.w3.org/TR/{name}/", f"https://www.w3.org/TR/{unversioned}/"))
    raise SystemExit(f"Unknown specification {name!r}: use dom, infra, html, selection-api, clipboard-apis, fileapi or a CSS module's short name.")


def AllSpecs() -> list[Spec]:
    """Every specification that has a checklist."""
    specs = [spec for spec in NAMED_SPECS.values() if spec.output.exists()]
    css = REPO_ROOT / "Krystal.Web/docs/specs/css"
    if css.is_dir():
        specs += [GetSpec(path.stem) for path in sorted(css.glob("*.md"))]
    return specs


# A minimal tree builder over html.parser, with the implied end tags the specifications' generators rely on.

VOID_ELEMENTS = {"area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "source", "track", "wbr"}
CLOSES_P = {"address", "article", "aside", "blockquote", "details", "div", "dl", "fieldset", "figcaption", "figure",
            "footer", "form", "h1", "h2", "h3", "h4", "h5", "h6", "header", "hr", "main", "menu", "nav", "ol", "p",
            "pre", "section", "table", "ul", "dd", "dt", "li"}


class Node:
    __slots__ = ("tag", "attrs", "children", "parent")

    def __init__(self, tag: str, attrs: dict[str, str], parent: "Node | None"):
        self.tag = tag
        self.attrs = attrs
        self.children: list["Node | str"] = []
        self.parent = parent

    def Elements(self):
        return (child for child in self.children if isinstance(child, Node))

    def Classes(self) -> set[str]:
        return set(self.attrs.get("class", "").split())


class TreeBuilder(html.parser.HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.root = Node("#root", {}, None)
        self.stack = [self.root]

    def _CloseUntil(self, tags: set[str], stop: set[str]):
        for i in range(len(self.stack) - 1, 0, -1):
            tag = self.stack[i].tag
            if tag in tags:
                del self.stack[i:]
                return
            if tag in stop:
                return

    def handle_starttag(self, tag, attrs):
        if tag == "body":
            self._CloseUntil({"head"}, set())
        if tag in CLOSES_P:
            self._CloseUntil({"p"}, {"div", "li", "dd", "dt", "td", "th", "blockquote", "section"})
        if tag == "li":
            self._CloseUntil({"li"}, {"ol", "ul", "menu"})
        elif tag in ("dt", "dd"):
            self._CloseUntil({"dt", "dd"}, {"dl"})
        elif tag in ("td", "th"):
            self._CloseUntil({"td", "th"}, {"tr", "table"})
        elif tag == "tr":
            self._CloseUntil({"tr"}, {"table", "tbody", "thead", "tfoot"})
        node = Node(tag, {name: value or "" for name, value in attrs}, self.stack[-1])
        self.stack[-1].children.append(node)
        if tag not in VOID_ELEMENTS:
            self.stack.append(node)

    def handle_startendtag(self, tag, attrs):
        self.handle_starttag(tag, attrs)
        if tag not in VOID_ELEMENTS and self.stack[-1].tag == tag:
            self.stack.pop()

    def handle_endtag(self, tag):
        for i in range(len(self.stack) - 1, 0, -1):
            if self.stack[i].tag == tag:
                del self.stack[i:]
                return

    def handle_data(self, data):
        self.stack[-1].children.append(data)


# Extraction.

SKIPPED_CLASSES = {"note", "example", "domintro", "XXX", "issue", "annotation", "mdn-anno", "wpt-tests-block",
                   "status", "def", "warning", "compat"}
SKIPPED_TAGS = {"script", "style", "pre", "aside", "details", "head", "nav", "figure", "table"}
STEPS_SENTENCE = re.compile(r"\bsteps?\s+(?:are|is|must be)\s+to\b|\bsteps\s+are\s+as\s+follows\b", re.I)
MAX_INTRO = 300
MAX_PROSE = 800
MAX_STEP = 400


def IsSkipped(node: Node) -> bool:
    return node.tag in SKIPPED_TAGS or bool(node.Classes() & SKIPPED_CLASSES)


def Text(node: "Node | str", exclude=("ol",)) -> str:
    """The node's text, without notes and examples, and without the lists in @p exclude."""
    if isinstance(node, str):
        return node
    if IsSkipped(node) or node.tag in exclude:
        return ""
    if node.tag == "ul":
        items = [Collapse(Text(child, exclude)) for child in node.Elements() if child.tag == "li"]
        return " " + "; ".join(item for item in items if item) + " "
    if node.tag == "br":
        return " "
    return "".join(Text(child, exclude) for child in node.children)


def Collapse(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip()


def Shorten(text: str, limit: int) -> str:
    return text if len(text) <= limit else text[: limit - 1].rstrip() + "…"


def Roman(number: int) -> str:
    numerals = [(10, "x"), (9, "ix"), (5, "v"), (4, "iv"), (1, "i")]
    result = ""
    for value, numeral in numerals:
        while number >= value:
            result += numeral
            number -= value
    return result


def Letters(number: int, upper: bool) -> str:
    result = ""
    while number > 0:
        number, remainder = divmod(number - 1, 26)
        result = chr((65 if upper else 97) + remainder) + result
    return result


def StepLabel(prefix: str, depth: int, index: int) -> str:
    """The label of step @p index at @p depth: 1., 1a., 1a.i., 1a.i.A., then numbers again."""
    match depth % 4:
        case 0:
            part = str(index) if depth == 0 else f".{index}"
        case 1:
            part = Letters(index, upper=False)
        case 2:
            part = f".{Roman(index)}"
        case _:
            part = f".{Letters(index, upper=True)}"
    return prefix + part


@dataclasses.dataclass
class Step:
    label: str
    text: str
    children: list["Step"]


@dataclasses.dataclass
class Algorithm:
    anchor: str
    name: str
    intro: str
    steps: list[Step]


@dataclasses.dataclass
class Section:
    anchor: str
    title: str
    depth: int
    algorithms: list[Algorithm]
    definitions: list[str] = dataclasses.field(default_factory=list)


def Steps(ol: Node, prefix: str = "", depth: int = 0) -> list[Step]:
    steps = []
    start = int(ol.attrs.get("start", "1") or 1)
    for index, li in enumerate((child for child in ol.Elements() if child.tag == "li"), start):
        label = StepLabel(prefix, depth, index)
        nested = [child for child in Descendants(li, stop={"ol"}) if child.tag == "ol"]
        children = []
        for sub in nested:
            children += Steps(sub, label, depth + 1)
        steps.append(Step(label + ".", Shorten(Collapse(Text(li)), MAX_STEP), children))
    return steps


def Descendants(node: Node, stop: set[str]):
    """The element descendants of @p node, not looking inside elements in @p stop or skipped ones."""
    for child in node.Elements():
        if IsSkipped(child):
            continue
        yield child
        if child.tag not in stop:
            yield from Descendants(child, stop)


def FirstDefinition(paragraph: Node) -> Node | None:
    for child in Descendants(paragraph, stop={"ol", "ul"}):
        if child.tag == "dfn" and child.attrs.get("id"):
            return child
    return None


def NextElement(node: Node) -> Node | None:
    siblings = node.parent.children
    for child in siblings[siblings.index(node) + 1:]:
        if isinstance(child, Node):
            if IsSkipped(child):
                continue
            return child
        if child.strip():
            return None
    return None


def AlgorithmName(dfn: Node) -> str:
    name = Collapse(Text(dfn, exclude=()))
    owner = Collapse(dfn.attrs.get("data-dfn-for", ""))
    if owner and " " not in owner and dfn.attrs.get("data-dfn-type") in ("method", "attribute", "constructor"):
        return f"{owner}.{name}"
    if owner and "/" not in owner:
        return f"{name} ({owner})"
    return name


def HeadingText(heading: Node) -> str:
    return Collapse(Text(heading, exclude=()).replace("¶", ""))


def Extract(root: Node) -> list[Section]:
    sections = [Section("", "Front matter", 2, [])]
    inside_steps = 0
    algorithm_div = None
    last_definition = ""
    member_definitions = set()

    def Visit(node: Node):
        nonlocal inside_steps, algorithm_div, last_definition
        if IsSkipped(node):
            return
        if re.fullmatch(r"h[2-6]", node.tag) and node.attrs.get("id"):
            anchor = SectionAnchor(node)
            sections.append(Section(anchor, HeadingText(node), int(node.tag[1]), []))
            last_definition = anchor
            return
        if node.tag == "dt" and not inside_steps:
            algorithm = MemberAt(node)
            if algorithm:
                sections[-1].algorithms.append(algorithm)
                member_definitions.add(id(NextElement(node)))
        if node.tag == "dd" and id(node) in member_definitions:
            # Its algorithm is the term's, so only its definitions are left to collect.
            for dfn in Descendants(node, stop=set()):
                if dfn.tag == "dfn" and dfn.attrs.get("id"):
                    sections[-1].definitions.append(dfn.attrs["id"])
            return
        if node.tag in ("p", "dd") and not inside_steps:
            in_algorithm_div = algorithm_div is not None
            algorithm = AlgorithmAt(node, in_algorithm_div) or StepsWithoutDefinition(node, in_algorithm_div,
                                                                                       last_definition)
            if algorithm:
                sections[-1].algorithms.append(algorithm)
                algorithm_div = None
        if node.tag == "dfn" and node.attrs.get("id"):
            last_definition = node.attrs["id"]
            sections[-1].definitions.append(node.attrs["id"])
        if (node.tag in ("ol", "dl") and not inside_steps and algorithm_div is not None
                and node.parent is algorithm_div):
            algorithm = (HeadedAlgorithm(node, sections[-1]) if node.tag == "ol" else None) or LeadInAlgorithm(node)
            if algorithm:
                sections[-1].algorithms.append(algorithm)
                algorithm_div = None
        is_div = node.tag == "div" and ("algorithm" in node.Classes() or "data-algorithm" in node.attrs)
        outer_div = algorithm_div
        if is_div:
            algorithm_div = node
        is_steps = node.tag == "ol"
        inside_steps += is_steps
        for child in list(node.Elements()):
            Visit(child)
        inside_steps -= is_steps
        if is_div:
            if algorithm_div is node:
                # A div that's only a sentence, as in "The <dfn>createObjectURL(obj)</dfn> static method must return ...".
                algorithm = ProseAlgorithm(node)
                if algorithm:
                    sections[-1].algorithms.append(algorithm)
            algorithm_div = outer_div

    for child in root.Elements():
        Visit(child)
    return [section for section in sections if section.anchor or section.algorithms]


def HeadedAlgorithm(steps: Node, section: Section) -> Algorithm | None:
    """The steps of an algorithm div that's headed by its own section, as Bikeshed's appendix algorithms are:
    `<div class=algorithm><h3 id=...>name</h3><dl><dt>Input<dd>...</dl><ol>...`, introduced by its inputs and
    outputs."""
    div = steps.parent
    heading = next((child for child in div.Elements() if re.fullmatch(r"h[2-6]", child.tag)), None)
    if heading is None or SectionAnchor(heading) != section.anchor:
        return None
    parts = []
    for child in div.Elements():
        if child.tag == "dl":
            term = ""
            for item in child.Elements():
                if item.tag == "dt":
                    term = Collapse(Text(item))
                elif item.tag == "dd":
                    parts.append(f"{term}: {Collapse(Text(item))}")
    intro = "; ".join(parts) or section.title
    # The heading defines the algorithm, as in `<h3 id=to-fire-a-clipboard-event><dfn id=fire-a-clipboard-event>`.
    dfn = next((child for child in Descendants(heading, stop=set()) if child.tag == "dfn" and child.attrs.get("id")),
               None)
    anchor = dfn.attrs["id"] if dfn is not None else section.anchor
    return Algorithm(anchor, HeadingText(heading), Shorten(intro, MAX_INTRO), Steps(steps))


def LeadInAlgorithm(steps: Node) -> Algorithm | None:
    """The steps of an algorithm div introduced by its own text rather than a paragraph, as the File API's are:
    `<div class=algorithm>To <dfn>process blob parts</dfn> ..., run the following steps: <ol>...`, or
    `The <a href=#dom-blob-blob>Blob()</a> constructor ... must run the following steps: <ol>...`. A definition list
    is the cases it switches on."""
    div = steps.parent
    lead_in = []
    for child in div.children[:div.children.index(steps)]:
        if isinstance(child, Node) and (re.fullmatch(r"h[2-6]|p|ol|ul|dl|div", child.tag) or IsSkipped(child)):
            return None
        lead_in.append(child)
    intro = Collapse("".join(Text(child) for child in lead_in))
    elements = [child for child in lead_in if isinstance(child, Node)]
    inner = [node for child in elements for node in [child, *Descendants(child, stop=set())]]
    dfn = next((node for node in inner if node.tag == "dfn" and node.attrs.get("id")), None)
    # It ends by naming its steps, or opens by defining the algorithm ("To <dfn>obtain a blob object</dfn> ...").
    if not (intro.endswith(":") or (dfn is not None and StartsWithDefinition(intro, dfn))):
        return None
    if dfn is not None:
        anchor, name = dfn.attrs["id"], AlgorithmName(dfn)
    else:
        # It's under the member it links to first, as in "The <a href=#dom-blob-blob>Blob()</a> constructor".
        link = next((node for node in inner if node.tag == "a" and node.attrs.get("href", "").startswith("#")), None)
        if link is None:
            return None
        anchor, name = link.attrs["href"][1:], Collapse(Text(link, exclude=()))
    return Algorithm(anchor, name, Shorten(intro, MAX_INTRO), Steps(steps) if steps.tag == "ol" else Cases(steps))


def ProseAlgorithm(div: Node) -> Algorithm | None:
    """An algorithm div that's one sentence defining an interface member, with no steps or paragraphs."""
    if any(re.fullmatch(r"h[2-6]|p|ol|ul|dl|div", child.tag) for child in div.Elements()):
        return None
    dfn = FirstDefinition(div)
    intro = Collapse(Text(div))
    if dfn is None or not IsInterfaceMember(dfn, intro):
        return None
    return Algorithm(dfn.attrs["id"], AlgorithmName(dfn), Shorten(intro, MAX_PROSE), [])


def SectionAnchor(heading: Node) -> str:
    """@p heading's anchor: its section's id where it has one, as ReSpec's are (`#selection-interface`), whose headings
    get generated ids (`#x3-selection-interface`)."""
    parent = heading.parent
    if parent is not None and "header-wrapper" in parent.Classes():
        parent = parent.parent
    if parent is not None and parent.tag == "section" and parent.attrs.get("id"):
        return parent.attrs["id"]
    return heading.attrs["id"]


def MemberAt(term: Node) -> Algorithm | None:
    """An interface member defined as a term and its description, as ReSpec's are: `<dt>The <dfn>addRange()</dfn>
    method</dt><dd><ol>...` or `<dd><p>The method must follow these steps:</p><ol>...`, or a description saying what
    it must do (`The attribute must return ...`)."""
    dfn = FirstDefinition(term)
    description = NextElement(term)
    if not dfn or description is None or description.tag != "dd":
        return None
    first = next(iter(description.Elements()), None)
    if first is not None and first.tag == "ol":
        return Algorithm(dfn.attrs["id"], AlgorithmName(dfn), Collapse(Text(term)), Steps(first))
    if first is not None and first.tag == "p":
        intro = Collapse(Text(first))
        following = NextElement(first)
        if following is not None and following.tag == "ol" and intro.endswith(":"):
            return Algorithm(dfn.attrs["id"], AlgorithmName(dfn), Shorten(intro, MAX_INTRO), Steps(following))
        if IsInterfaceMember(dfn, intro):
            return Algorithm(dfn.attrs["id"], AlgorithmName(dfn), Shorten(intro, MAX_PROSE), [])
    return None


def StartsWithDefinition(intro: str, dfn: Node) -> bool:
    """Whether the paragraph opens by defining an algorithm, as in "To <dfn>append</dfn> a node ..."."""
    name = Collapse(Text(dfn, exclude=()))
    opening = intro.split(",", 1)[0]
    if intro.startswith("To "):
        return name in opening[:len(name) + 40]
    # Otherwise it opens by naming what an algorithm computes, as in "The <dfn>union</dfn> of ... is the result of ...".
    return (intro.startswith("The ") and name in intro[:len(name) + 10]
            and bool(re.search(r"is the result of|creates a new|\breturns\b", intro)))


def IsInterfaceMember(dfn: Node, intro: str) -> bool:
    """Whether the paragraph defines an interface member's behaviour, as in "The <dfn>length</dfn> attribute must return ..."."""
    kind = dfn.attrs.get("data-dfn-type", "")
    return kind in ("method", "attribute", "constructor") and bool(re.search(r"\bmust\b", intro))


def Cases(dl: Node) -> list[Step]:
    """A definition list of the cases an algorithm switches on, as unnumbered steps."""
    cases = []
    terms = []
    for child in dl.Elements():
        if child.tag == "dt":
            terms.append(Collapse(Text(child)))
        elif child.tag == "dd":
            text = Collapse(Text(child))
            nested = [sub for sub in Descendants(child, stop={"ol"}) if sub.tag == "ol"]
            children = [step for sub in nested for step in Steps(sub)]
            cases.append(Step("•", Shorten(f"{' / '.join(terms)}: {text}", MAX_STEP), children))
            terms = []
    return cases


def AlgorithmAt(paragraph: Node, in_algorithm_div: bool) -> Algorithm | None:
    dfn = FirstDefinition(paragraph)
    if not dfn:
        return None
    intro = Collapse(Text(paragraph))
    following = NextElement(paragraph)
    if following is not None and following.tag == "ol":
        steps = Steps(following)
    elif (in_algorithm_div or STEPS_SENTENCE.search(intro) or StartsWithDefinition(intro, dfn)
          or IsInterfaceMember(dfn, intro)):
        steps = Cases(following) if following is not None and following.tag == "dl" else []
    else:
        return None
    return Algorithm(dfn.attrs["id"], AlgorithmName(dfn), Shorten(intro, MAX_INTRO if steps else MAX_PROSE), steps)


def StepsWithoutDefinition(paragraph: Node, in_algorithm_div: bool, anchor: str) -> Algorithm | None:
    """An algorithm whose paragraph defines nothing, as in "The value setter steps are to ...", under @p anchor: the
    definition it follows (the attribute whose setter it is), or the section's heading."""
    intro = Collapse(Text(paragraph))
    following = NextElement(paragraph)
    has_steps = following is not None and following.tag == "ol" and intro.endswith(":")
    names_steps = bool(re.search(r"\b(steps|algorithm)\b", intro, re.I))
    if not (STEPS_SENTENCE.search(intro) or (has_steps and (in_algorithm_div or names_steps))):
        return None
    steps = Steps(following) if has_steps else []
    # A paragraph that opens with a link, as in "The <a>value</a> setter steps", is under what it links to.
    link = next((child for child in Descendants(paragraph, stop={"ol", "ul"})
                 if child.tag == "a" and child.attrs.get("href", "").startswith("#")), None)
    if link is not None and intro.startswith("The " + Collapse(Text(link, exclude=()))):
        anchor = link.attrs["href"][1:]
    name = re.split(r":|\s(?:are|is)\s+(?:to|as follows)\b", intro, maxsplit=1)[0]
    name = Shorten(re.sub(r"\s(?:are|is)$", "", name), 80)
    return Algorithm(anchor, name, Shorten(intro, MAX_INTRO if steps else MAX_PROSE), steps)


# Output, keeping what reviewers wrote.


def EncodeAnchor(anchor: str) -> str:
    """@p anchor for a Markdown link's URL: `%`, spaces and parentheses (as in `hidden-state-(type=hidden)`)
    escaped, so the link ends at its own closing parenthesis."""
    return anchor.replace("%", "%25").replace(" ", "%20").replace("(", "%28").replace(")", "%29")


def DecodeAnchor(anchor: str) -> str:
    return urllib.parse.unquote(anchor)


SECTION_HEADING = re.compile(r"^#{2,6} \[.*\]\(.*#([^)]+)\)\s*$")
def Keys(anchors):
    """Each algorithm's key: its anchor, with `~2`, `~3` and so on for further algorithms under the same anchor."""
    counts = {}
    for anchor in anchors:
        counts[anchor] = counts.get(anchor, 0) + 1
        yield anchor if counts[anchor] == 1 else f"{anchor}~{counts[anchor]}"


# The header line naming the version of the specification a checklist was generated from.
GENERATED_LINE = re.compile(r"^Generated from <[^>]+> \(([^)]*)\)")
# What regenerating writes under an algorithm or section that changed since it was reviewed; ticking removes it.
CHANGED_NOTE = "> changed since"
REMOVED_NOTE = "> removed since"
ALGORITHM_LINE = re.compile(r"^- \[([ xX])\] \[.*?\]\(.*?#([^)\s]+)\)")
DEFAULT_STATUS = "Status: unreviewed"
DEFINITIONS_PREFIX = "<!-- definitions:"


@dataclasses.dataclass
class Kept:
    statuses: dict[str, str]
    checked: dict[str, bool]
    notes: dict[str, list[str]]
    section_notes: dict[str, list[str]]
    # Each algorithm's text as last generated (its line after the checkbox, and its steps), to flag a change.
    texts: dict[str, str] = dataclasses.field(default_factory=dict)
    # Each algorithm's name, and the algorithms each section had, to flag one that's gone.
    names: dict[str, str] = dataclasses.field(default_factory=dict)
    section_algorithms: dict[str, list[str]] = dataclasses.field(default_factory=dict)
    # The version of the specification the checklist was generated from.
    version: str = ""


def ReadKept(path: pathlib.Path) -> Kept:
    kept = Kept({}, {}, {}, {})
    if not path.exists():
        return kept
    section = None
    algorithm = None
    lines = path.read_text(encoding="utf-8-sig").splitlines()
    if len(lines) > 2 and (match := GENERATED_LINE.match(lines[2])):
        kept.version = match.group(1)
    elif len(lines) > 2 and (match := re.match(r"^Generated from <[^>]+> on ([\d-]+)", lines[2])):
        # A checklist from before versions were recorded: the version of its day.
        kept.version = f"the {match.group(1)} checklist"
    keys = Keys(DecodeAnchor(match.group(2)) for line in lines if (match := ALGORITHM_LINE.match(line)))
    for line in lines:
        if match := SECTION_HEADING.match(line):
            section, algorithm = DecodeAnchor(match.group(1)), None
        elif line.startswith("Status:") and section is not None:
            kept.statuses[section] = line.strip()
        elif match := ALGORITHM_LINE.match(line):
            algorithm = next(keys)
            kept.checked[algorithm] = match.group(1) != " "
            kept.texts[algorithm] = line[len("- [ ] "):]
            kept.names[algorithm] = re.match(r"\[(.*?)\]\(", line[len("- [ ] "):]).group(1)
            if section is not None:
                kept.section_algorithms.setdefault(section, []).append(algorithm)
        elif algorithm and line.startswith("  >"):
            kept.notes.setdefault(algorithm, []).append(line)
        elif algorithm and line.startswith("  ") and line.lstrip().startswith("- "):
            kept.texts[algorithm] += "\n" + line
        elif section is not None and not algorithm and line.startswith(">"):
            kept.section_notes.setdefault(section, []).append(line)
        elif line.startswith("#"):
            algorithm = None
    return kept


def WriteSteps(lines: list[str], steps: list[Step], indent: int):
    for step in steps:
        lines.append(f"{'  ' * indent}- {step.label} {step.text}".rstrip())
        WriteSteps(lines, step.children, indent + 1)


def Outdated(status: str) -> str:
    """@p status, marked outdated if it says the section was reviewed or is in review."""
    value = status.removeprefix("Status:").strip()
    if value.startswith(("reviewed", "in review")):
        return f"Status: outdated ({value.replace('(', '').replace(')', '')})"
    return status


def Render(spec: Spec, sections: list[Section], kept: Kept, page: str | None = None,
           fragment_links: dict[str, str] | None = None, version: str = "", flag: bool = True) -> str:
    total = sum(len(section.algorithms) for section in sections)
    title = f"{spec.title} review checklist" + (f": {sections[0].title}" if page else "")
    status = f"`python Krystal.Web/tools/spec_status.py {spec.name}{' ' + page if page else ''}`"
    lines = [
        f"# {title}",
        "",
        f"Generated from <{spec.url}> ({version or 'version unknown'}) on {datetime.date.today().isoformat()} by "
        f"`Krystal.Web/tools/spec_checklist.py`: {total} algorithms. Regenerating keeps each section's status line and the `>` notes under it, and each "
        f"algorithm's checkbox and the `>` notes under it. {status} reports where each algorithm is implemented and "
        "tested.",
        "",
        "Reviewing a section: find each algorithm's implementation (its `@see` link), label its steps as below "
        f"(`// 1.`, `// 1a.`, `// 1a.i.` with the step's text), fix or record divergences (a step left out on "
        "purpose as `// 3. (Skipped: <reason>.)` with a `DIFFERENCES.md` entry, a bug as a `// FIXME:`, a "
        "`[!shouldfail]` test and a `KNOWN-ISSUES.md` entry), tag the "
        f"tests that cover it (`[{spec.tag}:<anchor>]`), tick it, and set the section's status. A section without "
        "algorithms still has definitions and requirements to check against the code: note where they live in `>` "
        "lines under its status, and tag their tests with the definition's or the section's anchor.",
        "",
        "Statuses: `unreviewed`, `in review`, `reviewed (<date>)`, `n/a (<reason>)`, and `outdated (<status>)` for a "
        "section whose algorithms changed in the specification since: regenerating unticks a changed algorithm with "
        "a `> changed since` note, and notes one that's gone with `> removed since`, for the section to be reviewed "
        "again. An algorithm is ticked once it's reviewed; one that doesn't apply is ticked with a `> n/a: <reason>` "
        "note. "
        f"`python Krystal.Web/tools/spec_status.py {spec.name} --tick <section anchor>` ticks a section's algorithms and sets its "
        "status.",
    ]
    sections = [section for section in sections if section.anchor]
    def Link(anchor: str) -> str:
        """A link to @p anchor: for a paged specification, on its page of the multipage edition, which loads
        faster than the single page."""
        if not page:
            return f"{spec.url}#{EncodeAnchor(anchor)}"
        anchor_page = (fragment_links or {}).get(anchor, page) or "index"
        return f"{spec.url}multipage/{anchor_page}.html#{EncodeAnchor(anchor)}"

    since = kept.version or "the last checklist"
    keys = list(Keys(algorithm.anchor for section in sections for algorithm in section.algorithms))
    present = set(keys)
    remaining = iter(keys)
    for section in sections:
        rendered = []
        changed = False
        for algorithm in section.algorithms:
            key = next(remaining)
            heading = f"[{algorithm.name}]({Link(algorithm.anchor)}) — {algorithm.intro}"
            steps = []
            WriteSteps(steps, algorithm.steps, 1)
            text = "\n".join([heading, *steps])
            notes = list(kept.notes.get(key, []))
            checked = kept.checked.get(key, False)
            if not flag:
                pass
            elif key not in kept.texts:
                # A new algorithm: only a change if the checklist existed before.
                changed = changed or bool(kept.texts)
            elif kept.texts[key] != text:
                changed = True
                checked = False
                if not any(note.startswith("  " + CHANGED_NOTE) for note in notes):
                    notes.append(f"  {CHANGED_NOTE} {since}: review it again.")
            rendered += ["", f"- [{'x' if checked else ' '}] {heading}", *notes, *steps]
        section_notes = list(kept.section_notes.get(section.anchor, []))
        for key in kept.section_algorithms.get(section.anchor, []) if flag else []:
            if key not in present:
                changed = True
                note = f"{REMOVED_NOTE} {since}: {kept.names.get(key, key)} (#{key})."
                if note not in section_notes:
                    section_notes.append(note)
        status = kept.statuses.get(section.anchor, DEFAULT_STATUS)
        if changed:
            status = Outdated(status)
        lines += ["", f"{'#' * section.depth} [{section.title}]({Link(section.anchor)})", ""]
        lines.append(status)
        lines += section_notes
        algorithm_anchors = {algorithm.anchor for algorithm in section.algorithms}
        definitions = [anchor for anchor in section.definitions if anchor not in algorithm_anchors]
        if definitions:
            lines.append(f"{DEFINITIONS_PREFIX} {' '.join(definitions)} -->")
        lines += rendered
    return "\n".join(lines) + "\n"


def Fetch(url: str) -> str:
    request = urllib.request.Request(url, headers={"User-Agent": "KrystalEngine spec_checklist"})
    with urllib.request.urlopen(request) as response:
        return response.read().decode("utf-8")


def Version(spec: Spec, markup: str) -> str:
    """The version of @p spec that @p markup is: a WHATWG standard's commit snapshot, a ReSpec draft's latest commit
    (its rendering is dated the day it's rendered), or a Bikeshed draft's date."""
    if match := re.search(r"commit-snapshots/([0-9a-f]{40})/", markup):
        return f"{spec.url}commit-snapshots/{match.group(1)}/"
    if spec.rendered_url and (repo := re.fullmatch(r"https://([\w-]+)\.github\.io/([\w-]+)/", spec.url)):
        try:
            commits = json.loads(Fetch(f"https://api.github.com/repos/{repo.group(1)}/{repo.group(2)}/commits?per_page=1"))
            sha = commits[0]["sha"]
            date = commits[0]["commit"]["committer"]["date"][:10]
            return f"https://github.com/{repo.group(1)}/{repo.group(2)}/tree/{sha}, {date}"
        except (OSError, ValueError, KeyError, IndexError):
            return ""
    if match := re.search(r'<time class="dt-updated" datetime="([\d-]+)"', markup):
        return f"the {match.group(1)} draft"
    return ""


def Relative(path: pathlib.Path) -> str:
    try:
        return path.relative_to(REPO_ROOT).as_posix()
    except ValueError:
        return str(path)


def MergeKept(paths) -> Kept:
    """What reviewers wrote in all of @p paths, so a section keeps it when it moves to another page."""
    merged = Kept({}, {}, {}, {})
    for path in paths:
        kept = ReadKept(path)
        merged.statuses.update(kept.statuses)
        merged.checked.update(kept.checked)
        merged.notes.update(kept.notes)
        merged.section_notes.update(kept.section_notes)
        merged.texts.update(kept.texts)
        merged.names.update(kept.names)
        merged.section_algorithms.update(kept.section_algorithms)
        merged.version = merged.version or kept.version
    return merged


def Pages(sections: list[Section], fragment_links: dict[str, str]) -> dict[str, list[Section]]:
    """@p sections by the page of the multipage edition each is on, in order. A section whose anchor
    fragment-links.json doesn't list is on the page of the section before it."""
    pages: dict[str, list[Section]] = {}
    page = "index"
    for section in sections:
        # The multipage edition's first page, index.html, is listed as "".
        page = fragment_links.get(section.anchor, page) or "index"
        pages.setdefault(page, []).append(section)
    return pages


def GeneratePaged(spec: Spec, sections: list[Section], fragment_links_source: str | None, version: str,
                  flag: bool) -> None:
    if fragment_links_source:
        links = json.loads(pathlib.Path(fragment_links_source).read_text(encoding="utf-8"))
    else:
        links = json.loads(Fetch(spec.url + "multipage/fragment-links.json"))
    existing = sorted(spec.page_dir.glob("*.md")) if spec.page_dir.is_dir() else []
    kept = MergeKept(existing)
    sections = [section for section in sections if section.anchor]
    pages = Pages(sections, links)
    spec.page_dir.mkdir(parents=True, exist_ok=True)
    rows = []
    for page, page_sections in pages.items():
        path = spec.page_dir / f"{page}.md"
        path.write_text(Render(spec, page_sections, kept, page, links, version, flag), encoding="utf-8-sig", newline="\n")
        count = sum(len(section.algorithms) for section in page_sections)
        rows.append(f"| [{page_sections[0].title}]({spec.name}/{page}.md) | {len(page_sections)} | {count} |")
    for path in existing:
        if path.stem not in pages:
            print(f"warning: {Relative(path)} is no longer a page of the specification; move its notes and remove it")
    total = sum(len(section.algorithms) for section in sections)
    lines = [
        f"# {spec.title} review checklists",
        "",
        f"Generated from <{spec.url}> ({version or 'version unknown'}) on {datetime.date.today().isoformat()} by "
        f"`Krystal.Web/tools/spec_checklist.py`: {total} algorithms in {len(pages)} checklists, one per page of the multipage edition. Each is reviewed as "
        f"the DOM checklist is. `python Krystal.Web/tools/spec_status.py {spec.name}` reports each page's progress, and "
        f"`python Krystal.Web/tools/spec_status.py {spec.name} <page>` each of its sections'.",
        "",
        "| Page | Sections | Algorithms |",
        "| --- | --- | --- |",
        *rows,
    ]
    spec.output.write_text("\n".join(lines) + "\n", encoding="utf-8-sig", newline="\n")
    print(f"{Relative(spec.output)}: {len(pages)} pages, {len(sections)} sections, {total} algorithms")


def Generate(spec: Spec, source: str | None, fragment_links: str | None = None, flag: bool = True) -> None:
    markup = pathlib.Path(source).read_text(encoding="utf-8") if source else Fetch(spec.rendered_url or spec.url)
    builder = TreeBuilder()
    builder.feed(markup)
    builder.close()
    sections = Extract(builder.root)
    version = Version(spec, markup)
    if spec.paged:
        GeneratePaged(spec, sections, fragment_links, version, flag)
        return
    kept = ReadKept(spec.output)
    spec.output.parent.mkdir(parents=True, exist_ok=True)
    spec.output.write_text(Render(spec, sections, kept, version=version, flag=flag), encoding="utf-8-sig", newline="\n")
    total = sum(len(section.algorithms) for section in sections)
    print(f"{Relative(spec.output)}: {len(sections)} sections, {total} algorithms")


def Main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("specs", nargs="+", help="dom, infra, html, selection-api, clipboard-apis, fileapi, or a CSS module's short name")
    parser.add_argument("--html", help="a saved copy of the specification to read instead of fetching it")
    parser.add_argument("--fragment-links", help="a saved copy of HTML's multipage/fragment-links.json")
    parser.add_argument("--rebaseline", action="store_true",
                        help="after changing how this tool reads specifications: regenerate without flagging what "
                             "changed, since the specification didn't")
    args = parser.parse_args()
    if args.html and len(args.specs) != 1:
        raise SystemExit("--html takes one specification")
    for name in args.specs:
        Generate(GetSpec(name), args.html, args.fragment_links, not args.rebaseline)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    Main()
