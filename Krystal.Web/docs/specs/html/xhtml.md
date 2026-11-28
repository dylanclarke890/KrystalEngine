# HTML review checklist: 14 The XML syntax

Generated from <https://html.spec.whatwg.org/> (https://html.spec.whatwg.org/commit-snapshots/30f7046075a1c19999caef3a52388f64d96acad7/) on 2026-11-28 by `Krystal.Web/tools/spec_checklist.py`: 4 algorithms. Regenerating keeps each section's status line and the `>` notes under it, and each algorithm's checkbox and the `>` notes under it. `python Krystal.Web/tools/spec_status.py html xhtml` reports where each algorithm is implemented and tested.

Reviewing a section: find each algorithm's implementation (its `@see` link), label its steps as below (`// 1.`, `// 1a.`, `// 1a.i.` with the step's text), fix or record divergences (a step left out on purpose as `// 3. (Skipped: <reason>.)` with a `DIFFERENCES.md` entry, a bug as a `// FIXME:`, a `[!shouldfail]` test and a `KNOWN-ISSUES.md` entry), tag the tests that cover it (`[html:<anchor>]`), tick it, and set the section's status. A section without algorithms still has definitions and requirements to check against the code: note where they live in `>` lines under its status, and tag their tests with the definition's or the section's anchor.

Statuses: `unreviewed`, `in review`, `reviewed (<date>)`, `n/a (<reason>)`, and `outdated (<status>)` for a section whose algorithms changed in the specification since: regenerating unticks a changed algorithm with a `> changed since` note, and notes one that's gone with `> removed since`, for the section to be reviewed again. An algorithm is ticked once it's reviewed; one that doesn't apply is ticked with a `> n/a: <reason>` note. `python Krystal.Web/tools/spec_status.py html --tick <section anchor>` ticks a section's algorithms and sets its status.

## [14 The XML syntax](https://html.spec.whatwg.org/multipage/xhtml.html#the-xhtml-syntax)

Status: reviewed (2026-11-02)
> `XMLDocumentParser` (on libxml2) and `MarkupAccumulator`'s XML syntax.

### [14.1 Writing documents in the XML syntax](https://html.spec.whatwg.org/multipage/xhtml.html#writing-xhtml-documents)

Status: n/a (author conformance)

### [14.2 Parsing XML documents](https://html.spec.whatwg.org/multipage/xhtml.html#parsing-xhtml-documents)

Status: outdated (reviewed 2026-11-02)
> `XMLDocumentParser`; the XHTML public identifiers give HTML's named character references (`ExternalSubsetHandler`, `GetXHTMLEntity`). There's no scripting, so the parser never runs scripts and the parsing-blocking steps don't apply.
<!-- definitions: xml-parser xml-scripting-support-enabled feed-the-parser -->

- [ ] [When the user agent finishes parsing the children of the script element because…](https://html.spec.whatwg.org/multipage/xhtml.html#xml-scripting-support-disabled) — When the user agent finishes parsing the children of the script element because its end tag was parsed or because it is represented by an empty-element tag, the user agent must perform a microtask checkpoint, and then prepare the script element. If this causes there to be a pending parsing-blocking…
  > changed since the 2026-10-31 checklist: review it again.
  - 1. Block this instance of the XML parser, such that the event loop will not run tasks that invoke it.
  - 2. Spin the event loop until the parser's Document has no style sheet that is blocking scripts and the pending parsing-blocking script's ready to be parser-executed is true.
  - 3. Unblock this instance of the XML parser, such that tasks that invoke it can again be run.
  - 4. Execute the script element given by the pending parsing-blocking script.
  - 5. Set the pending parsing-blocking script to null.

### [14.3 Serializing XML fragments](https://html.spec.whatwg.org/multipage/xhtml.html#serialising-xhtml-fragments)

Status: reviewed (2026-11-02)
> `MarkupAccumulator` with the XML syntax; a template serializes its contents. With `RequireWellFormed::Yes` (`SerializeFragmentRequiringWellFormed`), the error cases make it throw an InvalidStateError; an element can't have two attributes with the same local name and namespace.
> Fixed: an element's children in no namespace didn't declare the empty default namespace when the element had one.

- [x] [XML fragment serialization algorithm](https://html.spec.whatwg.org/multipage/xhtml.html#xml-fragment-serialisation-algorithm) — The XML fragment serialization algorithm for a Document or Element node either returns a fragment of XML that represents that node or throws an exception.

- [x] [relevant child nodes](https://html.spec.whatwg.org/multipage/xhtml.html#relevant-child-nodes) — A node's relevant child nodes are those that apply given the following rules:
  - • For template elements: The relevant child nodes are the child nodes of the template element's template contents, if any.
  - • For all other nodes: The relevant child nodes are the child nodes of node itself, if any.

### [14.4 Parsing XML fragments](https://html.spec.whatwg.org/multipage/xhtml.html#parsing-xhtml-fragments)

Status: outdated (reviewed 2026-11-02)
> `XMLDocumentParser::ParseDocumentFragment`, which declares the namespaces in scope on the context element rather than parsing its start and end tags.
> Fixed: an ancestor's declaration of a prefix hid the context element's own, and a script's or style's markup was inserted as text rather than parsed.

- [ ] [XML fragment parsing algorithm](https://html.spec.whatwg.org/multipage/xhtml.html#xml-fragment-parsing-algorithm) — The XML fragment parsing algorithm given an Element or DocumentFragment node target and a string input, runs the following steps. They return a DocumentFragment.
  > changed since the 2026-10-31 checklist: review it again.
  - 1. Let context be the parser context element given target.
  - 2. Create a new XML parser.
  - 3. Feed the parser just created the string corresponding to the start tag of context, declaring all the namespace prefixes that are in scope on that element in the DOM, as well as declaring the default namespace (if any) that is in scope on that element in the DOM. A namespace prefix is in scope if the DOM lookupNamespaceURI() method on the element would return a non-null value for that prefix. The…
  - 4. Feed the parser just created the string input.
  - 5. Feed the parser just created the string corresponding to the end tag of context.
  - 6. If there is an XML well-formedness or XML namespace well-formedness error, then throw a "SyntaxError" DOMException.
  - 7. If the document element of the resulting Document has any sibling nodes, then throw a "SyntaxError" DOMException.
  - 8. Let newChildren be the resulting Document node's document element's children, in tree order.
  - 9. Let fragment be the result of creating a document fragment given context's node document.
  - 10. For each node of newChildren, in tree order: append node to fragment.
  - 11. Return fragment.
