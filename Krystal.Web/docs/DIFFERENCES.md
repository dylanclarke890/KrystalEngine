# Differences

Where Krystal.Web differs from the specifications and from Chrome (the reference the goldens compare against), by area, with the reason when it's known. Behaviour that's simply missing is in `KNOWN-ISSUES.md`, and conventions are in `OVERVIEW.md`.

Record a difference here when you make one, and remove it when Krystal.Web comes back in line.

## DOM

### From the specs

- There's no console, so what would be reported to it goes unreported: failed custom element constructions and upgrades, exceptions thrown by listeners, parse errors, SVG attribute parse errors and filter warnings, failed canvas reads and canvas saves past the state stack limit.
- There are no parallel queues: steps the specification runs in parallel run on the event loop's thread, waiting on timers or the host's loader strategy where they wait, or synchronously where they don't, and queue their tasks back as the specification's would. Those given a work queue run as a job on it instead (`EventLoop::RunInParallel`), which queues its completion back as a task of the document.
- With no garbage collector, `AbortSignal`'s garbage collection rule is kept with references: a source holds a dependent signal strongly while that signal has `abort` listeners or abort algorithms, and weakly otherwise, and an aborted signal lets go of its sources and dependents. `AbortSignal.timeout()`'s task keeps its signal alive whether or not it has listeners.
- An abort reason is an `Exception` rather than `any`: `abort()` takes a `Maybe<Exception>` (an `"AbortError"` when not given), `reason` is empty until the signal is aborted, and abort algorithms receive the reason as an `Exception`. `throwIfAborted()` returns the reason as an `ExceptionOr<void>` rather than throwing it.
- Callbacks are C++ `Func`s rather than callback interfaces, so there's no `this` value and no exceptions to report: `ResizeObserver` and `IntersectionObserver` take the entries and the observer. Promises are replaced the same way: `CustomElementRegistry::WhenDefined` takes a callback and `Element::RequestPointerLock` returns its result through one.
- Promises are `Promise<T>`, which C++ settles: fulfilled with a `T` (nothing for `Promise<void>`) or rejected with an `Exception` rather than any value, with reactions that run as microtasks and chain. There are no thenables: a reaction's result is a value, a `Promise` to follow, or an `ExceptionOr` whose exception rejects the next promise (as a throw would), and both of a reaction's callbacks give the same type, as there's no `any`. Animation `ready` and `finished` (`WebAnimation::Ready`/`Finished`) are fulfilled with nothing rather than the animation, as holding it would keep it alive. A document stands in for a promise's realm: `unhandledrejection` and `rejectionhandled` are fired at its window, and not at all for a document that has no window. Their `PromiseRejectionEvent`'s `promise` is a `PromiseBase` (any promise, whatever its type) and its `reason` an `Exception`, and nothing reports an unhandled rejection to a console.
- `CustomEvent`'s `detail` is typed by the host rather than `any`: `CustomEvent<T>` holds a `Maybe<T>`, empty for null.
- There are no JavaScript values (`any`), structured serialization or `structuredClone()`. `document.createEvent("customevent")` makes a `CustomEvent<EmptyTag>`, as there's no detail type to give it.
- `IntersectionObserver` is notified directly in the rendering update, where the specification queues a task.
- A task's document isn't checked for being fully active, as in Chrome and WebKit: a document that was never in a frame (`createHTMLDocument()`, `DOMParser`) runs its tasks, where the specification never runs them. A document's tasks wait while it's suspended and are dropped once it's stopped, except that a subresource load finishes regardless (`StoppedDocumentTask::Run`), as other documents may share it through the memory cache.
- `DOMContentLoaded` fires synchronously at the end of parsing (`FinishedParsing`), where the specification queues a task. `load` fires from a later task (`CheckCompleted`, then `ImplicitClose`).
- Event handler content attributes (`onclick="..."`) are scripts and stay inert: setting one doesn't replace a C++ handler as the specification's would. Handlers are set from C++ with `On<Name>()`/`SetOn<Name>()`. They're `Func<void(Event &)>` and cancel with `PreventDefault()`, so `onerror`'s arguments don't exist.
- A listener's global is the current target's window (`EventDispatcher::RelevantWindow`), since listeners are host code without realms. There's no `window.event` (the window's current event).
- The no-op legacy members are left out: `captureEvents()`/`releaseEvents()` on the window and the document, `document.clear()`, `Range.detach()`, `NodeIterator.detach()` and `window.blur()`. So is `webkitMatchesSelector()`, the legacy alias of `matches()`.
- Nodes are equal when their node types match, where the specification asks for the same interfaces: an `HTMLDocument` equals an `XMLDocument` with equal children.
- Documents have no origin and no base URL override, so cloning a document copies neither: the copy's base URL comes from its own URL and `<base>` element. `new Document()` skips setting its origin, and getting the base URL is the document base URL.
- With no origins, there's no `document.domain` and nothing is refused as cross-origin: a linked style sheet's rules can always be read, a canvas and its patterns are always origin-clean (`getImageData()` and `toDataUrl()` throw no `SecurityError`), `<use>` can load another file with no same-origin fetch mode, changing `crossorigin` reloads nothing, an `<feDisplacementMap>` takes any map (Filter Effects has it do nothing when its map shows the page, an image or `currentcolor`), and a dragged image can always be dropped as a file (`EventHandler::CanDropCurrentlyDraggedImageAsFile`).
- Adopt sets the node document and registry of every node in the subtree first, then enqueues the `adoptedCallback` reactions, then runs the adopting steps, where the specification does all three for each node in turn; so a node's adopting steps see the whole subtree moved.
- There are no global objects, so `DocumentFragment`, `Text` and `Comment` are constructed with a document, as is a `ProcessingInstruction` (`ProcessingInstruction::Create`). `new Range()` is `Document::CreateRange`.
- The Geometry Interfaces (`DOMPoint`, `DOMRect`, `DOMQuad`, `DOMMatrix` and their read-only bases) have no `toJSON()` and aren't serializable, and a `DOMMatrix` or `DOMMatrixReadOnly` made from a string doesn't check that the current global object is a `Window` (its first step), as there are no global objects or workers.
- There's no XPath (`XPathEvaluator`, `XPathExpression`, `XPathResult`, `Document.evaluate()` and `createExpression()`) and no XSLT (`XSLTProcessor`).
- A `NodeFilter` is a C++ subclass overriding `AcceptNode` rather than a callback interface or function, and returns a `FilterResult`, so it can't return a value other than `FILTER_ACCEPT`, `FILTER_REJECT` and `FILTER_SKIP`.
- Traversing a `NodeIterator` from inside its own filter throws an `InvalidStateError` before changing its candidate reference (`IteratorAlgorithms::Traverse`). The specification's traverse sets the candidate reference first, and when the filter throws, the inner traversal sets it to null, leaving the outer traversal with no candidate to continue from.
- Cloning a `ProcessingInstruction` updates the copy's attributes from its data, so its attribute map matches its data; the specification's clone sets only the target and data, leaving the copy's attribute map empty. `Document()` takes no arguments.
- The fallback base URL is always the document's URL: documents have no about base URL, which an iframe's `srcdoc` document or a document navigated to `about:blank` takes from its parent or initiator (skipped in `Document::FallbackBaseUrl`).
- There's no Content Security Policy: every `<base>` is allowed, and inline `<style>` sheets and `style` attributes are parsed unchecked (`SPEC-VIOLATION(CSP)`).
- Elements have no `nonce`: it serves only Content Security Policy, so there's no `[[CryptographicNonce]]`, no `nonce` IDL attribute, and the content attribute isn't hidden when an element is connected. The `nonce` attribute stays an ordinary attribute.
- `data:` and `javascript:` base URLs are always refused.
- `HTMLTemplateElement`'s content is a `DocumentFragment` in the element's own document; there's no inert template contents owner document. So a shadow root's adopted sheets are always cleared when it moves to another document (`ShadowRoot::OnAdopt`). Elements that create an element for a token would put in that document (ones the sanitizer drops, or ones dropped because their reference child moved) are made in the parser's own; and a template's top-level children serialize as inheriting a null custom element registry, as they would in that document.
- Customized built-in elements aren't supported: `is` is ignored, so an element created with an `is` value and no matching autonomous definition is uncustomized where the specification makes it `undefined` (an upgrade candidate).
- A document's `querySelector()` and `querySelectorAll()` match `:scope` as `:root`, its document element, as browsers do. Scope-match gives the document itself as the scoping root, which Selectors would make a featureless virtual root that matches nothing.
- After dispatch, nodes' default event handlers run for the nodes on the event's path, beginning with the target, unless the event was canceled or handled; the specification has only activation behaviour.
- Strings are UTF-8 (`DOMString`), so lengths and offsets into them count UTF-8 code units where the specification counts UTF-16 code units: a node's length, `CharacterData`'s `length` and offsets, and boundary point offsets into character data.
- Elements' user agent shadow roots (form controls, `<details>` and so on) are shadow roots whose mode is a third value, `UserAgent`: they're treated as closed (closed-shadow-hidden, and not returned by `shadowRoot`).
- Find a slot gives the children of a `<details>` element its user agent shadow root's slots by HTML's rendering rules: the first `<summary>` child goes to the summary slot and the other children to the content slot (`HTMLDetailsElement::SlotForHostChild`).
- Assign slottables clears the assigned slot of a slottable the slot no longer finds, so a slottable that's removed from its host or renamed away from its slot isn't assigned any more, as in browsers. The specification only ever sets the assigned slot, so it would keep pointing at the old slot (and the event path would still go through it).
- Inserting or moving a slottable into the host of a manual shadow root assigns a slot for it, as browsers do and as `imperative-slot-api.html` in the web platform tests expects, so a node given to `assign()` before it was the host's child is assigned once it is. The specification assigns a slot on insertion and move only in named shadow roots.
- `Document::Body()` is the first `<body>` child of the html element, for code that wants a body element. The specification's body element, which can also be a `<frameset>`, and `document.body` are `BodyOrFrameset()` and `SetBodyOrFrameset()`.
- The `[SameObject]` collections of tables (`rows`, `tBodies`, a section's `rows`, a row's `cells`), forms (`elements`) and selects (`options`, `selectedOptions`), and a labelable element's `labels`, are held weakly by their element, since a collection holds its element: they're the same object while something holds them, and a new one after.
- Markup is given as strings: there are no Trusted Types, so `innerHTML`, `outerHTML`, `insertAdjacentHTML()`, the Unsafe HTML insertion methods and `parseHTMLUnsafe()` take no `TrustedHTML` (nor `TrustedHTMLParserOptions`), and the Unsafe methods have no `runScripts` option, as there's no scripting. `Document::ParseHTMLUnsafe` and `Document::ParseHTML` take the document whose settings the new one gets, which the specification finds from the current global object.
- Attribute values are strings too: without Trusted Types, set an attribute, set an existing attribute value (`Attr`'s `value`, `nodeValue` and `textContent`), `setAttribute()` and `setAttributeNS()` skip getting a trusted type compliant attribute value and use the value as it is.
- `insertAdjacentElement()`, `insertAdjacentText()` and `insertAdjacentHTML()` take an `InsertAdjacentWhere` rather than a string, so matching the string ASCII case-insensitively is left to the caller; insert adjacent throws a `SyntaxError` for a value outside the enum.
- Creating a custom element synchronously calls its definition's factory with an element already created (custom, with the definition), rather than constructing a JavaScript constructor: there's no active custom element constructor map, and the factory's checks on the result (no attributes, children or parent, and the right document) stand in for create an element's. A failure gives an `HTMLUnknownElement` whose state is `failed`.
- The sanitizer's IDL unions of a string and a dictionary (`SanitizerElement`, `SanitizerAttribute`, `SanitizerPI` and the like) are the dictionaries, which a string converts to as canonicalizing it would (`u8"div"` is a `SanitizerElementNamespace` in the HTML namespace). The options' `(Sanitizer or SanitizerConfig or SanitizerPresets)` is `html::SanitizerInput`. A configuration's lists hold an element or attribute once, by name and namespace, so an element list's "contains" and "remove" ignore the attribute lists of a `SanitizerElementNamespaceWithAttributes`.
- `innerHTML`, `outerHTML` and `insertAdjacentHTML()` keep their own fragment parsing (`CreateFragmentForInnerOuterHTML`) rather than the specification's Legacy fragment parser mode; the HTML insertion methods (`setHTML()` and the rest, and their Unsafe counterparts) follow the specification's algorithms in `HTMLInsertionAlgorithms`.
- Setting `outerHTML` on an element whose parent is a `DocumentFragment` throws `NoModificationAllowedError`, as Chrome does; the specification parses the markup as if in a `<body>`. Setting it also merges the text nodes that end up next to each other where the element was, which the specification doesn't, as Chrome does.
- `innerText` (and `outerText`) is the text iterator's plain text of the element's contents, which approximates the rendered text collection steps rather than following them.
- A `ResizeObserver` or `IntersectionObserver` belongs to whoever created it, since there's no garbage collector, and disconnects when it's destroyed.
- Element reflection covers only `popovertarget` and `commandfor`, one element per attribute (`ExplicitlySetAttrElementsMap`): there are no reflected arrays of elements.
- `Document::CreateEvent` throws `NotSupportedError` for `devicemotionevent` and `deviceorientationevent`, whose interfaces don't exist, and `storageevent`, as there's no Web storage. A `customevent` is a `CustomEvent<RefPtr<SerializedScriptValue>>`, its detail standing for `any`.
- Shadow roots' reference targets (`ShadowRoot::ReferenceTarget`, `shadowrootreferencetarget`) follow the open pull requests whatwg/dom#1353 and whatwg/html#10995 rather than a published specification, as Chrome ships them. Serialising a declarative shadow root escapes the `shadowrootreferencetarget` value like any other attribute value, which the pull request leaves out.
- There's no Fullscreen API (`requestFullscreen()`, `fullscreenElement`, `:fullscreen`, `::backdrop` for it): without script, a host that wants an element to fill the screen makes the window fullscreen and lays the page out for it itself.
- `MouseEvent`'s `offsetX` and `offsetY` are in the target's own coordinates, with the transforms on it and its ancestors applied, as in Chrome; CSSOM View says to ignore them.
- A `Blob`'s `text()` and `bytes()` read its bytes at once and settle their promise in a task on the file reading task source, rather than reading all bytes from a stream: there are no streams. `ReadText()` and `ReadBytes()` read at once for C++ callers.
- Blob URLs are `BlobUrlStore::CreateObjectUrl()` and `RevokeObjectUrl()`, as there's no `URL` interface to have `createObjectURL()` and `revokeObjectURL()`. With no origins, they're `blob:null/<uuid>` (as in Chrome for an opaque origin), and any document can load or revoke any of them: there are no partitions to check. A load finds its URL's entry as it starts, rather than as the URL is parsed, so revoking a URL before a load of it starts fails the load. A load reads the whole blob (there's no `Range` header). A document's blob URLs are revoked as it unloads from its frame; a document that never had one keeps them until they're revoked.

### From Chrome

- `initKeyboardEvent()` sets `key` from its fifth argument, as UI Events says; Chrome ignores the argument, leaving `key` empty.

## HTML parser

### From the specs

- HTML isn't streamed into an existing tree, so the parser has no fragment parser abort requested, fragment parser close promise or invalid reference child steps: the steps that check or settle them are skipped, and a fragment parser runs once, over all of its input. Its script target document and parser scripting disabled are its scripting mode (`ParserScriptingMode`).
- Parse errors aren't reported: there's no console, so the parser recovers from each one as specified and says nothing (the `xmlns` attribute checks in create an element for a token are skipped).
- A `script` end tag in the "text" insertion mode only pops the script and restores the original insertion mode: with no scripting there's no microtask checkpoint, insertion point or script nesting level, the script isn't prepared, and there's never a pending parsing-blocking script, so the parser never pauses or spins the event loop. An SVG `script` end tag in foreign content likewise only pops it, as the SVG script isn't processed.

## HTML elements and forms

### From the specs

- In quirks mode, a fragment finds an `<a>` whose `name` matches it ASCII case-insensitively (`#foo` scrolls to `name=FOO`), as in Chrome; the specification compares names exactly.
- A file input's files come from the host: a user's click (on the input or its button) or `showPicker()` asks it with a `FileChooser` (`WebClient::RunOpenPanel`, which cancels without a host picker), and its answer fires `input` and `change`, or `cancel`, as it comes rather than in a queued task. There's no file icon, as in Chrome, and no directory uploads (`webkitdirectory` is non-standard). Files can also be dropped, or set from C++ (`FileInputType::SetFiles`).
- A click opens a date, time or colour picker, or a text field's datalist suggestions, only while the window has transient activation, as in Chrome (`InputType::HasTransientActivation`), and doesn't consume it. So the host's input opens them, but `Click()` from C++ without user input doesn't; changes to a field's text or its datalist still update shown suggestions.
- A text field's datalist suggestions are those whose value starts with the field's text, then those that contain it (or whose labels do, when labels are shown), ignoring ASCII case only, as WebKit matches them (`TextFieldInputType::Suggestions`). There's no find in page to match as it does, so other case differences and diacritics don't match.
- A colour input's value is parsed and serialised as WebKit does it (`ColorInputType`): `currentcolor` parses as black, and sRGB components (alpha too) round to the nearest of 0 to 255, where the specification rounds towards +∞.
- The user agent style sheets (`html.css`, `quirks.css`) and the elements' presentational hints (`CollectPresentationalHintsForAttribute`) are close to Chrome's rather than the rendering section's rules. Where they differ: `align` is a hint on every HTML element, and `div`, `p` and table parts align their descendants too (the internal `-internal-left`, `-internal-center` and `-internal-right`); a table's `frame` gives thin solid borders rather than outset ones, and a table's `valign` is mapped; an `hr`'s `color` sets its border and background colours, and its `size` gives a height of the size less two, or no bottom border when it's 1 or not a number, even with `color` or `noshade` (where the specification gives half the size as border widths); a hidden table part isn't rendered rather than being collapsed; `ol`'s `start` and `reversed` and the lists' `list-item` counter resets are applied by list item numbering rather than as `counter-reset` hints; only `bdi`, `output`, `hr` and elements with a `dir` are `unicode-bidi: isolate`, not every block-level element; headings are styled by element (`h1` to `h6`) rather than by computed heading level (`:heading()`); `sub` and `sup` keep the inherited `line-height`; `nobr wbr` isn't given back normal white space; `mark` is `Mark` on `MarkText`; and in quirks mode a table's text colour is the body's rather than inherited.
- Selection offsets (`selectionStart`, `selectionEnd`, `setSelectionRange()`) are UTF-8 byte offsets, snapped to the start of a character, where the specification counts UTF-16 code units. `maxlength` and `minlength` count UTF-16 code units, as the specification does.
- There are no nested browsing contexts: a page has its main frame only, and `<iframe>`, `<object>` and `<embed>` reflect their attributes but load no document, so there's no sandboxing and no `sandbox` token list.
- `<frame>` is an `HTMLUnknownElement`, as there's no frame tree; the specification gives it `HTMLFrameElement`. `<frameset>` is an `HTMLFrameSetElement` (it can be the body element, and forwards window event handlers) but isn't laid out as frames.
- Microdata (`itemscope`, `itemprop`, `itemtype`, `itemid` and `itemref`) isn't processed, as in browsers: there's no way to read a document's items, and no conversion to vCard, iCalendar or JSON.
- The rules for parsing integers give an error outside `int64`'s range (`Numbers::ParseInteger`); the specification's have no limit.
- Dates and times later than 275760-09-13T00:00, the latest a script `Date` can be, aren't parsed, and nor are times with more than three digits after the seconds' full stop, since `DateComponents` keeps seconds to the millisecond; the specification parses both. Chrome does the same.
- The machine-readable values of `<time>` (its `datetime` attribute or contents) and of `<ins>` and `<del>`'s `datetime` attribute aren't parsed, as in browsers: nothing reads them. So there are no parsers for yearless dates, time-zone offsets, global dates and times, durations or dates with optional times.
- Setting an options collection's indexed property (`HTMLSelectElement::SetItem`) at index 100,000 or more does nothing, as in Chrome; the specification limits only the length setter.
- Moving a `<source>` into a `<picture>` (`moveBefore()`) selects its images' sources again, as inserting one does (`HTMLSourceElement::OnMove`), and so does moving an `<img>` into one; the specification's moving steps count only a move out of, or within, a picture.
- Updating an image's data follows `ImageLoader` rather than the specification's steps: there's one image request, not a current and a pending one; the memory cache (`CachedResourceLoader`) stands in for the list of available images; load and error events go through an event sender rather than element tasks; and a document without a living render tree loads no images, where the specification waits until it's fully active. The default source size, `100vw`, is truncated to whole pixels, and a `srcset` width or height descriptor over 2,147,483,647 is an error.
- An image map's areas with a shape are hit before its default areas, whatever their order (`HTMLMapElement::MapMouseEvent`), as in Chrome; the specification layers the areas in tree order, so a default area earlier in the map covers the later ones.
- A list item's list owner and ordinal value come from its enclosing list (`RenderListItem.cpp`'s `EnclosingList`: the closest `ol`, `ul` or element with style containment, else its parent) and the `list-item` counter, as in Chrome, rather than the specification's steps. A `menu` isn't an enclosing list, but its `list-item` counter reset numbers its items as the specification does, and an item under an element without a box is still numbered in its owner's sequence.
- There are no openers, as the host opens new windows: links and forms ignore `rel=noopener` and `rel=opener` (the tokens are still supported), and following a link skips getting its noopener. There are no referrers either (no `Referer` header or `document.referrer`), so `rel=noreferrer` changes nothing: form submission skips its referrer policy (`FrameLoader::SubmitForm`), and the one a link computes isn't read.
- `select()` on a text control focuses it, as browsers do; the specification only selects its text. Resetting a form from its own `reset` event does nothing (a reset is locked while it runs), as in Chrome; the specification would reset again.
- Activating interactive content inside a summary, such as a link or a text field, doesn't toggle its details (`HTMLSummaryElement::ActivationBehavior`), as in Chrome; the specification's activation behaviour toggles it whatever the event's target.
- A details element closes for its name group only once it's connected (`HTMLDetailsElement::OnPostConnection`): open details with the same name stay open in a disconnected tree, and when that tree is connected the earlier ones close rather than the later. The specification's insertion steps run in any tree, as each is inserted.
- A script's `src`, `text`, `innerText` and `textContent` setters take plain strings, as there are no Trusted Types, so they keep no script text. `HTMLScriptElement::Supports` gives the specification's answer although no script runs.
- A legacy colour value that starts with `#` keeps the 128 code points after it (`Colors::ParseLegacyColorValue`), as Chrome does; the specification truncates to 128 code points before removing the `#`.
- In design mode the body takes the focus when its content is pressed, as in Chrome and WebKit, though the specification's editing host is the document element.
- A pragma (`<meta http-equiv>`) runs again when the element's `http-equiv` or `content` changes, as in Chrome; the specification runs it only when the element is inserted.
- An option the parser pops (`OpenElementStack::Pop`) updates its select's `<selectedcontent>` elements again, as its children are parsed after its post-connection steps; the specification updates them only when it's inserted, so a parsed selected option would leave them empty.
- `:optional` matches every input that isn't required, including those `required` doesn't apply to (such as range and colour inputs), as in Chrome; the specification matches only inputs to which `required` applies.
- A customizable select's picker icon has the `content` `\25BE` where the specification has `counter(fake-counter-name, disclosure-open)`, and, with no `field-sizing` or `calc-size()`, its minimum sizes are plain lengths. An option makes its internal shadow tree only once it has a label.
- A select's size of 0 is the default display size, as in Chrome; the specification makes it a display size of 0, which selects nothing.
- The topmost popover ancestor counts a popover's source when it's an open popover itself, as Chrome does (`Element::TopmostPopoverAncestor`); the specification looks only for popovers the source is a descendant of.
- `DataTransfer` departs from the specification: a data transfer made with `new DataTransfer()` isn't a drag's, so its `dropEffect` and `effectAllowed` can't be set; types are trimmed, and `text/plain;…`, `text/html;…` and `text/uri-list;…` are normalised to the bare type; `getData("url")` returns the whole URI list rather than its first URL; HTML and URI list data are sanitised for other applications; `setDragImage()` with an `img` in a document snapshots the element rather than taking its image; and `getAsFile()` returns the same `File` each time. Drags are processed by `DragController` and `EventHandler`, not by the specification's processing model.
- `<marquee>`'s `behavior`, `direction`, `scrollamount`, `scrolldelay` and `loop` aren't presentational hints, because the `-webkit-marquee-*` properties are dropped. A marquee moves as Chrome moves it: a Web Animation of its shadow tree's mover's `transform`, one per loop, from the marquee's content box and the contents' max-content width (or height).
- Form control state isn't saved or restored, as there's no session history: form-associated custom elements have no `formStateRestoreCallback`, and `ElementInternals.setFormValue()`'s state is kept but never used.
- The `width` and `height` of `<img>`, `<col>` and `<colgroup>` ignore a relative length (`5*`, `Dimensions::ParseHTMLMultiLength`); the specification's rules for parsing dimension values read it as 5 pixels.
- A `<style>` element unblocks rendering as soon as its sheet and critical subresources are processed (`HTMLStyleElement::NotifyLoadedSheetAndAllCriticalSubresources`), rather than in the task that fires its `load` event, so a sheet without imports never holds back a rendering update.
- The number-like input types' values (`ParseToDoubleForNumberType`, `ParseToDecimalForNumberType`) accept a full stop followed directly by an exponent (`1.e5`), which isn't a valid floating-point number.
- A `pattern` attribute is an ICU regular expression rather than an ECMAScript one with the `v` flag (`BaseTextInputType::PatternMismatch`). They mostly agree (classes, set operations, `\p{...}` properties, matching by code point, unknown escapes being errors), but exotic syntax can differ: ICU has possessive quantifiers and `(?i)`-style flags, and lacks the `v` flag's string literals in classes (`\q{...}`).

### From Chrome

- Text fields have no browser extras: no caps lock indicator on password fields (WebKit's on macOS), no generated strong passwords (Safari's), and no recent searches on search fields (WebKit's non-standard `results` attribute).
- `inputmode`, `enterkeyhint` and `autocapitalize` reflect but change nothing, as there's no on-screen keyboard.
- There are no interest invokers (`interestfor`, the `interest` and `loseinterest` events, `interest-delay` and `:interest-source`/`:interest-target`): Chrome ships them, but they're an Open UI proposal that isn't in the HTML standard yet.
- Access keys follow the specification where Chrome doesn't: `accessKeyLabel` exists (Chrome has no such attribute), `accesskey="x y"` assigns the first token that's one code point (Chrome needs the whole value to match the key), and a legend's access key runs its accesskey delegatee's command (Chrome clicks the legend).
- A textarea's `wrap` has no legacy `physical` and `on` aliases of `hard`, which Chrome keeps.
- A number, range or date input whose value comes from its `value` attribute (not changed by the user or script) can suffer from a step mismatch, as the specification says; Chrome reports one only once the value is dirty (`<input type=number step=0.5 value=1.2>` has `stepMismatch` false there), though it reports range underflow and overflow either way.
- A marquee follows the specification where Chrome doesn't: setting `loop` to 0 or a negative number other than -1 is ignored (Chrome throws an `IndexSizeError`), and a `scrolldelay` under 60 without `truespeed` is 60 (Chrome uses 85).
- Textareas aren't resizable by default (`Settings::TextAreasAreResizable` is false), by choice: an application's text areas rarely want a grip each. Chrome's are. The setting, or `resize` on the element, opts in.
- A search field's clear button shows whenever the field has a value, as the Adwaita theme does; Chrome shows it only while the field is focused or hovered.
- Krystal.Web breaks lines between adjacent atomic inlines (inline-block controls) with no space between them, where Chrome keeps them together (seen in the `ranges` golden).

## CSS parsing and CSSOM

### From the specs

- A table with a caption has one client rect, covering both, as in Chrome; CSSOM View gives the table box and the caption box a rect each.
- An alternative style sheet without a title never applies, as in Chrome; CSSOM's add a CSS style sheet enables every untitled sheet (`TreeScopeStyleSheets::Collect`).
- An `xml-stylesheet` processing instruction after the root element, outside the prolog, still loads its sheet, and one without an `href` loads the document itself as its sheet, as in Chrome; CSSOM loads neither (`ProcessingInstruction::CheckStyleSheet`).
- A quoted generic family (`"serif"`) serialises unquoted (`SerialiseFontFamily` quotes only what isn't an identifier), so it reads back as the generic.
- Some shorthand serialisations differ from other browsers': `background-size: 10px` is `10px auto`, `animation: none` serialises as `auto`, `outline: none` as `currentcolor`, `offset: none` as `normal`.
- `attr()` lowercases its attribute name when parsed in an HTML document (`Parse<AttrParameters>`), so it no longer matches a camel-case attribute on an SVG element there; the specification lowercases it only to compare with the attributes of HTML elements.
- An empty string keyframes name (`animation-name: ""`) becomes an empty `<custom-ident>` that serialises as nothing.
- `@supports` condition text is trimmed of ASCII whitespace and the vertical tab.
- `CSSStyleSheet.insertRule()` throws an `InvalidStateError` for any `@namespace` rule it can't insert, as Chrome does, where the specification throws a `HierarchyRequestError` for one placed after other rules (`CSSStyleSheet::InsertRule`).
- Setting `selectorText` to a selector list of more than 8,192 components (`css::RuleEntry::MaximumSelectorComponentCount`) does nothing; a parsed style sheet splits such a rule into several.
- `MediaQueryList.matches` evaluates its queries again when the environment may have changed since they were last evaluated, as browsers do, where the specification returns the matches state as the last rendering update left it; `change` events still wait for the update (`MediaQueryList::Matches`).
- `getComputedStyle()`'s declarations are empty only while the element is disconnected (`CSSComputedStyleDeclaration::HasDeclarations`): an element outside the flat tree, such as an unassigned child of a shadow host, or in a document without a frame, still has its resolved values.
- `CSS.registerProperty()` (`DOMCSSNamespace::RegisterProperty`) throws a `SyntaxError` for a syntax other than `*` without an initial value, as Chrome and WebKit do and as `@property` requires, where the specification now gives it the guaranteed-invalid value. `CSS.supports()` and `CSS.registerProperty()` take the document that stands in for the global.
- `CSSStyleSheet` has no `replace()`: it's `replaceSync()` (`ReplaceSync`) with a promise, as both drop `@import` rules, and there are no promises.
- Whitespace tokens serialise compactly: in normal mode a run of spaces and tabs is one space and each newline another (`a \n b` becomes `a   b`); in custom property mode whitespace keeps its length and its newlines, with tabs as spaces. In custom property mode a dimension keeps its original text, escapes included (`10\70 x`).
- Media features read the page and its Krystal.Web client, which the host answers for. Without a host's answers, `hover`/`any-hover` and the pointer features are a mouse's (hover, fine pointer), the screen is an 8-bit sRGB one and the user has no preferences.
- Scripting counts as enabled for an element in a frame, though there's no script engine: the application plays the part of scripts. So `(scripting)` matches `enabled`, and images with `loading=lazy` are lazy-loaded (the specification loads them eagerly when scripting is disabled). The HTML parser still treats scripting as disabled (`<noscript>` is parsed as markup).
- There's no CSS Painting API: `paint()` is an unknown function, as its images are drawn by paint worklets that scripts register.
- There are no view transitions: `@view-transition` is an unknown at-rule, `view-transition-name`/`-class` are unknown properties, and `:active-view-transition(-type)` and the `::view-transition*` pseudo-elements are invalid selectors.
- There's no paged media: `@page` is an unknown at-rule (no `CSSPageRule`, page selectors, `size` descriptor or `page` property), and `overflow-block: paged` matches only the `print` media type.
- Non-standard properties are unknown properties: `buffered-rendering` (SVG Tiny 1.2's rendering hint, which Chrome parses), `-webkit-text-fill-color` (Compatibility; text is filled with `color`), `-webkit-font-smoothing`, `-webkit-user-modify`, `-webkit-user-drag`, `-webkit-tap-highlight-color`, `-webkit-background-size`, `-webkit-text-combine`, `-webkit-ruby-position`, `-webkit-line-align`, `-webkit-column-progression`, `-webkit-mask-position` and the `-apple-*` properties. Others are internal properties (`-internal-*`) that only the user agent's style sheets and C++ set: `-webkit-user-modify` and `-webkit-user-drag` (from `contenteditable` and `draggable`), `-webkit-locale` (from `lang`), `-webkit-text-security` (password fields, which mask with discs; the circle and square masks are gone), `-webkit-text-decorations-in-effect`, `-webkit-rtl-ordering` and the `mask-position` longhands (`-webkit-mask-position-x` and `-webkit-mask-position-y`), so only the shorthand can be set. `line-break: after-white-space` is internal too (from `contenteditable`). `border-spacing` is a single property, as the specification defines it, not a shorthand of `-webkit-border-horizontal-spacing` and `-webkit-border-vertical-spacing`.
- Legacy and prefixed aliases of standard properties are unknown properties (`word-wrap`, `grid-gap`, `font-stretch`, `-webkit-animation`, `-webkit-border-before`, `-epub-writing-mode` and the rest): use the standard names. So there are no webkit-cased CSSOM attributes, and `CSSFontFaceDescriptors` has no `fontStretch`.
- Prefixed keywords are unknown values: `-webkit-flex`, `-webkit-min-content` and the other sizing spellings (`-webkit-fill-available` is the standard `stretch`), `-webkit-sticky`, `-webkit-isolate`, `-webkit-grab`, `-webkit-text`, `-webkit-body`, `-webkit-pictograph`, `-webkit-xxx-large` and the rest, and `-apple-` keywords aren't read as `-webkit-` ones. So are WebKit's legacy `intrinsic` and `min-intrinsic` sizing keywords: use `fit-content` and `min-content`. What the user agent needs is internal: `<center>` and `align` use `-internal-left`, `-internal-center` and `-internal-right`, `<img align=middle>` uses `-internal-baseline-middle`, and `<rt>` uses `font-size: -internal-ruby-text`. The `-webkit-link`, `-webkit-activelink` and `-webkit-focus-ring-color` colour keywords are kept.
- Prefixed functions are unknown: `-webkit-linear-gradient()`, `-webkit-radial-gradient()`, their repeating forms and `-webkit-gradient()` (Compatibility), `-webkit-cross-fade()`, `-webkit-image-set()`, `-webkit-filter()` and `-webkit-calc()`; use the standard ones. The non-standard `-webkit-canvas()` and `-webkit-named-image()` images are gone.
- `initial-letter` takes one or two non-negative numbers (a size, and a sink that defaults to the size), as WebKit's `-webkit-initial-letter` did: the sink isn't required to be an integer, zero is allowed, and the `drop` and `raise` keywords aren't supported.
- `user-select`'s initial value is `text`, not `auto`.
- `<baseline-position>` must put `first` or `last` before `baseline` (`BaselinePosition`), as Chrome and the web platform tests require, where the grammar's `&&` also allows `baseline last`.
- `hyphenate-limit-chars` and `hyphenate-limit-lines` animate discretely, not by computed value type.
- An unknown `::-webkit-*` pseudo-element is a parse error, where Selectors keeps it valid (matching nothing) for compatibility.
- `CSSOMString` can't be null, so nullable attributes are empty for null (`Href()`, `Title()`), and the rule model can't tell an empty `supports()` from none (so `@import "a" supports()` serialises without it); `CSSPropertyRule` omits an empty `syntax`.
- Style sheets from `<link>`, `@import` and processing instructions are always strict about their type: they must be `text/css` or have no type, where the specifications take a same-origin sheet of any type in quirks mode.
- The Typed OM's numeric factory functions (`CSS.px()` and the rest) are `CSSNumericFactory`'s static functions (`CSSNumericFactory::Px(10)`), not members of the `CSS` namespace (`DOMCSSNamespace`).
- `CSS.highlights` is the document's `Document::GetHighlightRegistry()`. `Highlight`'s setlike and `HighlightRegistry`'s maplike are their `Add`/`Has`/`Delete`/`Clear`/`Size` and `Set`/`Get`/`Has`/`Delete`/`Clear`/`Size` members, with the ranges and names in insertion order through `HighlightRanges()` and `HighlightNames()`; there's no `forEach()` or iterators. A highlight's `type` isn't exposed to assistive technologies yet.
- A Typed OM property map parses and reifies values in its document: a `styleMap` whose rule is in no document's style sheet reads as empty, and setting or appending to it throws a `TypeError`.
- A Typed OM colour value serialises, and is set in a style, as the colour function its components make (`rgb(50% 255 none / 100%)`); the specification gives colour values no serialisation yet ("TODO add stringifiers"), nor says how they match a property's grammar.
- `CSSColorValue.parse()` gives a plain `CSSStyleValue` for a colour function whose components its colour value can't hold, where the specification reifies every colour function as one: a relative colour, `none` in `hwb()`, and a calculation of numbers (`calc(255 / 2)`, as `CSSNumericValue.parse()` only takes lengths and percentages here). A number given for a percentage component, or a percentage for a number, is converted with CSS Color's reference range (`lch(50% 75 30)` reifies its chroma as 50%).
- `StylePropertyMap::Set()` throws a `NotSupportedError` for a value that becomes a pair whose two values are equal, and a `TypeError` for a quad that would coalesce, as WebKit does, as their serialisation wouldn't represent them.

## Style (cascade and computed values)

### From the specs

- Border, outline and column-rule widths are snapped to device pixels after the `zoom` applies, as in Chrome, not when computed; the specifications snap the computed width, before the zoom, which can leave a zoomed border a fraction of a device pixel (`UsedLineWidth`). The computed width is kept unsnapped and `getComputedStyle()` reports the snapped width without the zoom.
- There's no history, so every link is unvisited: `:visited` never matches and there are no visited link styles (no per-link-state cascade, visited colours or `<body vlink>` colour). `:link` matches every link.

### From Chrome

- A computed `letter-spacing` of zero serialises as `normal`, as the computed value can't tell `normal` from `0`; Chrome serialises `letter-spacing: 0` as `0px`.

## Animations

### From the specs

- Keyframes are given from C++ as `KeyframesInput` (null, a list of `InputKeyframe`s or `InputPropertyIndexedKeyframes`), with properties named by their IDL attributes and values as CSS text.
- A transition that finishes naturally is removed from the running transitions before it's completed (`DocumentTimeline::TransitionDidComplete` only records transitions that are still running), so it isn't recorded in the completed transitions.

## Layout

### From the specs

- `display: -webkit-box` and `-webkit-inline-box` (Compatibility) are parse errors: there's no legacy box layout or `-webkit-line-clamp`; use flex and `line-clamp`.

- In the new pipeline, a cell's `max-width` limits how narrow its column can get as well as how wide it asks to be, as in Chrome: its content overflows it. CSS Tables has it limit only the most the cell asks for.
- In the new pipeline, a column's fixed `width` isn't the least it can be, as in Chrome: a table too narrow for its columns narrows it to its cells' content. CSS Tables counts it in the column's minimum.
- In the new pipeline, a scroll container with a percentage height in a table cell, where neither the cell nor its table has a height for it to resolve against, is as high as its content, as in Chrome. CSS Tables has it 0 high.
- In the new pipeline, the bottom margins of a box's last children collapse with its own if its height is auto and comes to its content's, whatever its `min-height` and `max-height` say, and are dropped if those change it, as in Chrome. In CSS 2 they only collapse if `min-height` is zero, whatever `max-height` does, and otherwise add to the content's height.

### From Chrome

- In the new pipeline, the fixed table layout keeps the width a cell of the first row or a column asks for between its `min-width` and `max-width`, as CSS Tables says and Firefox does (Chrome ignores the cell's `min-width`), and a column's `max-width` limits its width in both layouts (Chrome ignores it).
- Inline layout snaps to whole pixels in the block direction: font metrics, line positions, list markers and the baselines that blocks, flex and grid items, tables and MathML take from their lines are integers, which can put lines a fraction of a pixel away from Chrome's. Subpixel inline layout (upstream's `SubpixelInlineLayoutEnabled`) isn't planned.
- Ordered list markers sit a little further from their text than Chrome's (the `decorations` golden); this is marker layout, not painting.

## Painting

### From the specs

- Only a JPEG's EXIF metadata gives a density-corrected size, as in Chrome: PNG's `eXIf` chunk and WebP's `EXIF` chunk are ignored, though the specification takes the EXIF tags "as defined by the relevant codec".
- PDF isn't an image format: `Image::Create` makes SVG images from `image/svg+xml` and bitmaps from everything else, so a PDF is a broken image. A PDF renderer is too heavy for now; Chrome draws a PDF's first page.
- Dashes follow SVG and canvas (an odd-length pattern is repeated, each contour restarts the pattern, a zero-length dash with round or square caps draws a dot or square, and an empty, negative, non-finite or zero-sum pattern strokes solid), except that more than 100,000 dashes on a contour strokes it solid (`detail::MaxDashes`). `StrokeStyle::MiterLimit` defaults to 10 (canvas's default; SVG's is 4), and a width of 0 strokes a hairline one target pixel wide, as Skia does (canvas callers skip such strokes).
- Degenerate gradients (a line of zero length, or circles that coincide) are solid fills, as Skia's, where canvas paints nothing: the last colour when padded and the average colour when reflected or repeated. A padded radial gradient whose circles coincide but have a radius is the first colour inside the circle and the last outside.
- A `clip-path` on an inline box in several pieces clips them all at once, with the first piece's box as its reference box, as in Chrome. The CSS working group resolved to clip each piece by its own box (w3c/csswg-drafts#6383), which isn't in the specification yet.
- Compositing operators on draws are bounded, as Skia's: only what a draw covers changes, and antialiased edges blend over. A layer composited with an operator covers its whole clip.
- A pattern that doesn't repeat along an axis (canvas's `repeat-x`, `repeat-y` and `no-repeat`) extends its edge texels along that axis (the shader clamps the coordinate); the canvas specification and Skia leave it transparent there.
- `clipToImageBuffer` is drawn by Krystal.Booey as a layer that the mask's texture masks (`DestinationIn`) at the `Restore` or `EndTransparencyLayer` that ends it, where Skia and Core Graphics clip to the image's alpha directly. A buffer with no texture clips everything out.
- Where a shape's edge lies on a clip's edge, both partly cover the edge pixels and the product is fainter (half times half is a quarter, not a half), the same seam Skia-based browsers have.

### From Chrome

- Chrome decodes images off the main thread as it rasterises, so a decode never stalls the page. Krystal.Web decodes a large still image (over 500KB decoded) on the host's work queue the first time an element paints it, even where it's visible, drawing nothing until it's decoded; WebKit does that only in a layer's first paint, which would stall the page for an image that loads later. Later decodes of a visible image, small images and an animation's first frame decode as they're drawn (a large animation's later frames decode ahead on the work queue), unless `decoding=async` asks otherwise, and `decoding=sync` always does.
- Text is heavier in Chrome on Windows (DirectWrite hinting and contrast) than in Render2D (FreeType greyscale, hinted), with a mean difference of about 7 to 8, largest on glyph edges; glyph and box positions match. So the `text`, `decorations`, `selection` and the other text-heavy goldens are report-only against Chrome. Krystal.Web's synthetic bold is also drawn a little heavier than Chrome's (a 24th of the em against about a 25th at 14px).
- The theme is Adwaita's (`ControlFactory::Type` has only `Adwaita`), so the `controls`, `ranges`, `selects`, `textfields`, `dates` and picker goldens are report-only against Chrome (the date goldens also because Chrome on Windows uses the system's regional date format). Selection colours are Adwaita's (the accent colour at 30%), not Chrome's blue, and the focus ring is Adwaita's 2-unit ring where Chrome draws its own.
- Chrome fills selection only over text and line ends; Krystal.Web fills selection gaps in blocks.
- A broken image without alt text shows Krystal.Web's own icon (`BrokenImageIcon`, a torn picture drawn as shapes) centred in a grey outline, and is 20 by 20 (the 16 by 16 icon and 4 units of padding) unless it's sized; the icon is left out where it doesn't fit. Chrome draws its own icon. With alt text, both show only the text.
- Chrome's wavy underline is taller and its skip-ink gaps a little wider.
- A dashed rounded border whose sides have different widths spaces its dashes along a slightly shorter centerline than Chrome's (by about 4px on a 105x40 box with a 12px radius), so its gaps come out a little different (`BorderPainter::DrawBoxSideFromPath`).
- Chrome tiles `border-image-repeat: repeat` and `space` its own way, so the `border-images` golden is report-only. Stripes sliced at a third of a non-square box skew at tile joins in both.
- Chrome draws an SVG `<pattern>`'s content at its final transform; Krystal.Web draws the tile into an image buffer at the scale it's painted at and uses it as a brush, so a pattern with a rotating transform has differing tile edges.
- Chrome antialiases twice where its rounded border is a clip plus a fill (an edge pixel covered 0.38 shows 0.38 squared); Render2D's single coverage is closer to the true area, so golden comparisons differ there.
- A `box-shadow` is painted by clipping the shadow out of the box a pixel inside an opaque box's edge; without that, a light seam shows along every shadowed box's antialiased edge.
- Chrome's backdrop-filter blur mirrors its edges; Render2D duplicates the nearest edge texel (`FilterEdgeMode::Duplicate`), so the `backdrop` golden differs a little along blurred glass edges.
- Chrome's `mask-border` golden was captured with the prefixed `-webkit-mask-box-image`, which always keeps the middle, so it's report-only.
- A box with its own layer in a multi-column flow is cut at the column edges where it's painted, as in WebKit: a relatively positioned box offset past the end of its column shows the overflow at the top of the next one. Chrome fragments by layout position and paints the offset box whole, so the `multicol` golden keeps its relatively positioned box clear of a column edge.

## Compositing and scrolling

### From the specs

- `clientLeft` is the left border only (`RenderBox::ClientLeft`), even when a right-to-left scroller's vertical scrollbar is on the left; CSSOM View adds the scrollbar's width then.

### From Chrome

- The compositor has no damage tracking: each painted frame draws the whole layer tree into the host's target, as a game engine redraws its frames in full rather than presenting changed rects of a buffer it keeps. Painting is still damage-driven: the view repaints only damaged tiles, and `View::NeedsPaint()` lets a host skip frames where nothing changed.
- Scrollbars are classic by default, as Chrome's on Windows: they always show and take layout space, 21 px for `auto`, 13 px for `thin` and 0 for `none`, with a rounded thumb of at least 40 px and no buttons. Chrome's are 15 px. A host can choose overlay scrollbars instead (`ScrollbarThemeAdwaita::SetUsesOverlayScrollbars`), as GNOME's: they take no layout space, draw over the content as a thin thumb that widens with a trough under the mouse, show while the mouse moves over their area or it scrolls, and fade out over a second, two seconds after the last of those; the view's turn light over a dark document background, as WebKit's. Chrome's overlay scrollbars (on Android and macOS) look and fade their own way. With `scrollbar-color`, the track colour fills the tracks and the scroll corner, and the thumb is drawn in the thumb colour, a step lighter (for a dark thumb) or darker (a light one) while it's hovered and two while it's pressed; Chrome shades hovered and pressed thumbs its own way.
- A wheel's notches scroll smoothly, as Chrome's do, unless `Settings::ScrollAnimatorEnabled` is off (in a scroll snap container, always), with the timing of a smooth scroll, which isn't measured against Chrome's; a touchpad's pan follows the fingers. A notch is the system's lines (or a page) at 100/3 px per line, and Shift turns the vertical wheel horizontal. Keyboard scrolling moves 40 px for an arrow, a page for Page Up and Page Down, Space and Shift+Space, and to the ends for Home and End, animated unless `Settings::ScrollAnimatorEnabled` is off, and with the timing of a smooth scroll, which isn't measured against Chrome's keyboard.
- A smooth scroll takes Chrome's time, the square root of the distance in 60ths of a second up to 1.5 s, on a `cubic-bezier(0.4, 0, 0, 1)` fitted to Chrome's. A smooth scroll that's retargeted starts again from where it has got to, easing out, and its speed isn't carried over.
- A snap area larger than its snapport snaps to its aligned position when a scroll lands outside it, where Chrome goes to the closest position in which it covers the snapport: both are valid snap positions. A snap position is within 30% of the snapport for `proximity`, which is the user agent's to choose.
- Wheel events made by script don't scroll, as in Chrome.

## Text and fonts

### From the specs

- Password fields mask one character per code point (`RenderText::SecureText`), so a character outside the BMP gets one mask.
- Fonts come only from the host (`FontDatabase`, `View::AddFontDirectory`) and the bundled faces: there's no lookup of the operating system's fonts and no fallback to them, so text renders the same on every machine. The system font keywords (`caption`, `icon`, `menu`, `message-box`, `small-caption`, `status-bar`) are the host's too (`SettingsValues::SystemFonts`): by default the standard family, at Chrome's sizes on Windows (12px for `menu`, `small-caption` and `status-bar`, 16px for the others), where Chrome uses the system's fonts (Segoe UI for those three).
- There's no CSS Font Loading API (`FontFace`, `FontFaceSet`, `document.fonts`), nor its string parsers for descriptors: it's for scripts, and a host adds fonts with `FontDatabase` (`AddFontFile`, `AddFontData`) or `View::AddFontDirectory`. Web fonts come only from `@font-face` rules.
- A `tab-size` given as a number of spaces counts the space of the font the tab is drawn with, which can be a fallback font, without letter or word spacing (`FontCascade::TabWidth`); css-text counts the space of the nearest block container's font, with its letter and word spacing.

### From Chrome

- `hyphens: auto` never hyphenates, as there are no hyphenation dictionaries (`text::CanHyphenate` in `Krystal.Text/Hyphenation.hpp` is false for every language), which css-text allows; Chrome hyphenates the languages it has downloaded dictionaries for.
- `text-transform: full-width` is supported, as in Firefox and Safari: a character's full-width form is what its `<narrow>` decomposition maps it to, or the character whose `<wide>` decomposition maps to it. Chrome doesn't parse the value.
- Hinting defaults to slight (`FontHinting::Slight`, vertical snapping only), and is off under a transform or synthetic oblique. Pens snap to a quarter pixel horizontally (four glyph variants, `GlyphAtlas::SubpixelPositions`) and to a whole pixel vertically. There's no LCD antialiasing. See *Painting* for how this compares with Chrome's text.
- Chrome hints Ahem's boxes differently, leaving seams between them, so the `webfonts` and `textfields` goldens are report-only.

## SVG

- The `d` property takes `none | path()`, as Chrome does, rather than SVG 2's `none | <string>` (a bare path data string); the `d` attribute still takes path data (`SVGPathData`).
### From the specs

- `SVGSVGElement`'s deprecated no-op methods (`suspendRedraw`, `unsuspendRedraw`, `unsuspendRedrawAll` and `forceRedraw`) are left out.
- `SVGAElement` doesn't include `HTMLHyperlinkElementUtils`, as in Chrome: its `href` is `SVGURIReference`'s `SVGAnimatedString`, which the mixin's `href` string would clash with.
- `getIntersectionList`, `getEnclosureList`, `checkIntersection` and `checkEnclosure` take a graphics element's region sensitive to hit detection to be its painted bounds (nothing when its `pointer-events` is `none`), rather than its shape and the pointer-events rules.

- The deprecated `zoomAndPan` attribute and `SVGZoomAndPan` interface aren't supported; `zoomAndPan()` in an `svgView(...)` fragment is parsed and ignored. So, as in Chrome and Firefox, a standalone SVG document isn't zoomed or panned by the user (WebKit pans it with an Alt-drag); the host can set `currentScale` and `currentTranslate`.
- `selectSubString` clamps `nchars` to the characters after `charnum`, as in Chrome, where SVG 2 throws an `IndexSizeError` when `charnum + nchars` reaches the character count; it selects through editing positions rather than a range whose boundary points are character offsets in the element.
- `getComputedTextLength` sums the fragments' unstretched widths, so `lengthAdjust="spacingAndGlyphs"` doesn't change it.
- An `<svg>` element doesn't expose the window's event handlers, where SVG 2 includes `WindowEventHandlers` on it: as in Chrome and HTML's target algorithm, only the body and frameset elements reach the window, and `SetOnResize()` and the like on an `<svg>` are the element's own. Chrome forwards `onunload`, `onresize` and `onscroll` content attributes of an outermost `<svg>` to the window, but event handler content attributes are inert here. Set these on the window instead.
- SVG 1.1's fonts (`<font>`, `<font-face>` and the other font elements) and `<cursor>` element aren't supported, as SVG 2 removed them. A `src` in `@font-face` with `format("svg")` is skipped as an unsupported format, as in Chrome, and a `cursor: url()` is always loaded as an image, never as a reference to a `<cursor>` element.
- `mask-border` isn't applied to SVG elements, as in Chrome, though CSS Masking gives it to all the elements it lists for `mask`.
- A percentage in a `<clipPath>`'s or `<mask>`'s content is of the viewport of the `<svg>` that it's in, as in Chrome, also when an HTML box refers to it; CSS Masking resolves it against the box's reference box.
- An SVG element whose only mask layer refers to a `<mask>` that isn't there is painted unmasked, as in Chrome, where CSS Masking has it masked by transparent black.
- Setting `SVGLength.value` or `SVGAngle.value` keeps the unit, converting the new value to it, as Chrome and Firefox do; SVG 2 makes the value a unitless number (a `calc()` length still becomes a number). Setting a length in a unit that can't be resolved (say `vw` without an associated element) throws a `NotSupportedError`, as in Chrome.
- `systemLanguage` also matches each of the user's preferred languages by its primary language (`fr-CA` matches `fr` and `fr-FR`), as SVG 2's implementation note suggests a user interface add it and Chrome compares primary languages.
- A same-document URL reference without a fragment (such as `href=""`) targets no element, as in Chrome, where SVG 2 makes it the root element.
- An elliptical arc in path data that ends where it starts is drawn as a zero-length line, as in Chrome, rather than left out, so markers and line caps still see its vertex.
- Path data whose commands differ only in being absolute or relative still interpolates, as in Chrome: each segment's coordinates take the first path's kind up to halfway and the second's after. SVG 2 asks for the same types of commands.
- `preserveAspectRatio`'s keywords are matched with their case as given, as in Chrome, rather than ASCII case-insensitively as SVG 2's CSS value definition syntax would.
- The `transform`, `gradientTransform` and `patternTransform` attributes aren't presentation attributes for the `transform` property: the element keeps them as its transform list, which applies when no `transform`, `translate`, `rotate` or `scale` property is set (`SVGGraphicsElement::AnimatedLocalTransform`).
- Gradients, patterns, markers and the like in an element that isn't displayed can't be referred to, as in Chrome, unless that's a `<g>` or never displayed anyway (such as `<defs>`): not those in an `<svg style="display: none">`, say. SVG 2 has them work wherever they are.
- A gradient or pattern that has no effect on a shape (a pattern with no content or no size, or one whose transform can't be inverted) leaves it the fallback colour in its `fill` or `stroke`, as in Chrome, where SVG 2 has the fallback only for references that aren't valid.
- A `<use>` instances only SVG 1.1's template elements (the structural and graphics elements and the text content elements), as in Chrome: a reference to any other element is invalid, and such elements inside the referenced one are left out of the shadow tree. SVG 2 lets any SVG element be cloned.
- What Filter Effects leaves open for invalid filter primitives: an `<feTurbulence>` with a negative `baseFrequency` (as in Chrome) or `numOctaves` takes the initial ones, and lighting without a light source is transparent black, as in Chrome. An `<feSpotLight>`'s `limitingConeAngle` of 0 is no cone, as in Chrome, where the spec has no cone only when the attribute is absent.

### From Chrome

- In the new pipeline, every SVG element that SVG 2 has establish a stacking context isolates the blended elements in it (an outermost `<svg>`, a `<use>` and an inner `<svg>` that clips, say); Chrome isolates only those in a group with an effect of its own. The outermost `<svg>` keeps its place in its flow, though.
- In the new pipeline, a clip path, mask or filter whose units are the bounding box (`objectBoundingBox`) is ignored on an element whose box has no width or no height, as SVG 2 has every such effect. Browsers make the element invisible instead.
- `SVGClipPathElement` derives from `SVGGraphicsElement`, and `SVGMaskElement` and `SVGPatternElement` include `SVGTests`, as in Chrome: css-masking derives the clip path's interface from `SVGElement` with a `transform` of its own and gives neither it nor the mask's `SVGTests` (though their elements take the conditional processing attributes), and SVG 2 gives `<pattern>` no conditional processing attributes.
- A `<marker>`'s `refX` or `refY` percentage is of its view box's size, as SVG 2 says, or without a view box of its viewport's, which SVG 2 doesn't cover.
- A gradient takes its stops from the nearest gradient in its template chain that has `<stop>` children, as in Chrome, where SVG 2 takes the template's content only when the gradient has no children other than descriptive elements (so an `<animate>` child alone would leave it without stops), and through a shadow tree rather than reading the template's stops directly.
- Nothing inside a `<foreignObject>` is composited: its positioned boxes are painted into the foreign object's layer, in SVG coordinates, whatever their styles ask for (the layer lists that compositing goes by leave it out; `RenderLayer::PaintForeignObjectLayers`). So `backdrop-filter`, which only composited layers draw, isn't drawn there, and `transform` and `opacity` animations there run on the page rather than on layers. Chrome composites them; doing so would take the SVG's transforms and viewport clip into the graphics layer tree.
- Filters run on the GPU in float textures: a Gaussian blur is a true Gaussian rather than three box blurs, and nothing is quantised between effects, so an edge-detecting convolution of a smooth gradient stays smooth where Chrome amplifies the banding.
- `viewportElement` is the nearest `<svg>` ancestor, or a `<symbol>` that a `<use>` instances, as SVG 2 lists the elements that establish a viewport; Chrome also returns any `<symbol>` or `<image>` ancestor.
- `clip` isn't a presentation attribute, as SVG 2 leaves it out; Chrome keeps it from SVG 1.1.
- A non-rendered shape's geometry isn't computed, so `isPointInFill`, `isPointInStroke`, `getTotalLength` and `getPointAtLength` throw an `InvalidStateError` for it, as SVG 2 allows, and `getBBox` returns an empty rectangle; Chrome computes the geometry from the shape's style. A `<path>`'s length and points come from its path data either way.

## MathML

### From the specs

- `<menclose>` is kept, though MathML Core doesn't have it.
- MathML elements take no `href`, so there are no MathML links.
- `display: math` isn't supported. MathML elements displayed as blocks or inline are laid out as math instead, and their children are blockified and don't float, as `display: math` would have it.

### From Chrome

- Three behaviours differ from Chrome's: token heights are rounded, `<mtd>`'s padding differs, and `<mi>` has no italic correction. So the `mathml` golden is report-only against Chrome, for these and for DirectWrite's glyphs.
- Chrome draws no `<menclose>`; the golden uses a stretched brace instead.
- `autofocus` works on MathML elements, as the specification says (`MathMLElement::OnInsert`). Chrome only runs it for HTML and SVG elements, although `focus()` works on a MathML element with a `tabindex`.

## Canvas

### From the specs

- `toDataUrl` encodes the pixels read back from the buffer (PNG, JPEG and WebP, with libpng, libjpeg-turbo and libwebp). A quality outside 0 to 1, or none, encodes at the encoders' best (100); Chrome's default JPEG quality is 0.92.
- A filter needs the canvas's computed style (`SetFilterStringWithoutUpdatingStyle`).
- While the current transform can't be inverted, the transform methods, the path methods and drawing do nothing, as in Chrome; the specification multiplies the matrix and adds the points regardless, so `scale(0, 1)` then `scale(1, 2)` leaves the vertical scale at 1 here, where the specification's is 2.
- `letterSpacing` and `wordSpacing` reject the units whose resolution the specification leaves undefined (`lh`, `rlh`, the viewport units and the container query units; whatwg/html#10893).
- `letterSpacing` and `wordSpacing` reject `calc()` lengths (`calc(1em + 2px)`), as Chrome and WebKit do: the specification parses a CSS `<length>`, but only a number with a unit is converted to pixels against the canvas's font (`ParseSpacing`).
- The text preparation algorithm replaces vertical tabs with spaces too; the specification replaces only ASCII whitespace.
- `arcTo()` with a negative radius throws before it ensures there's a subpath, so the path is unchanged, and `createPattern()` checks its repetition before the image's usability, so an unusable image with a bad repetition throws rather than returning null.
- There's no `toBlob()`: `toDataUrl()` encodes the pixels synchronously.
- A canvas always gets a `RenderHTMLCanvas` and is always replaced, so its fallback content is never rendered; the specification renders the fallback content when scripting is disabled, which it always is here.
- A `display-p3` canvas draws in sRGB, as painting has no wide gamut colours yet: colours outside sRGB are clipped as they're drawn, so its image data (converted to Display P3) never holds them. Image data is converted between sRGB and Display P3 when it's read and written, as the specification has it.

### From Chrome

- Stroked canvas text differs slightly, so the `canvas-text` golden is report-only (DirectWrite leaves seams between Ahem's boxes).

## Editing and selection

### From the specs

- `selectstart` fires as in Chrome and WebKit: at the pressed node on each mouse press that starts or extends a selection, even over a range (so twice for a double click), at the caret when the keyboard turns it into a range, and for select all; never for script. The Selection API fires it at the new range's start, only when the selection was empty or collapsed.
- `selectionchange` is scheduled only when the selection's boundary points or direction change, and not for a range outside the document before and after, as in Chrome: setting the selection it already has, or a range's boundary point to where it is, isn't a change. The Selection API schedules one whenever the selection gets a new range or its range's boundary points are set.
- `Selection.modify()` keeps the anchor where it is, as in WebKit, so the direction is where the focus ends up from it; the Selection API sets the direction to the movement's first. The frame's selection resolves `"left"` and `"right"` by the text's direction where it moves.
- A clipboard event fires at the element where the selection starts, or the body if there's no selection, whether or not the selection is editable and whatever has focus, as in Chrome (`ClipboardAlgorithms::FireClipboardEvent`). The Clipboard API fires it at the focused node outside an editable context.
- The async clipboard API's `Clipboard` is the window's (`Window::GetClipboard()`), as there's no navigator to have it (`navigator.clipboard`).
- The async clipboard API (`Clipboard`, `ClipboardItem`) has no permissions to ask for: reading needs a transient activation and the editor client's `CanPaste`, as a page's paste command does, and writing a transient activation and its `CanCopyCut`, as its copy command does. Writing without a transient activation (which Chrome grants a focused page) isn't allowed.
- The async clipboard API's steps "in parallel" run straight away on the main thread, where the host's system clipboard is read; what they queue is queued as the specification says. A `ClipboardItem` read from the clipboard reads its representations' data when `getType()` asks for it, as the specification does.
- Where the async clipboard API's steps can't be what's meant, they follow the evident intent, as Chrome does: `readText()` resolves with the clipboard's `text/plain` data (the specification reacts to a new representation's data, which is never set); a blob written takes its type from its item's key, `web ` before a web custom format's (the specification gives a string the type without the prefix, which writing then rejects); an item of only web custom formats can read them (the specification leaves it no originating item); and `read()` stops once it rejects an unsanitized type it can't give.
- HTML that the async clipboard API reads is sanitized as pasted HTML is, unless it's asked for unsanitized; nothing written is sanitized. The system clipboard doesn't keep an item's presentation style.
- `clipboardchange` fires as the host says the system clipboard changed (Krystal.Booey's `View::SystemClipboardChanged()`, which PAL's window reports on Windows), whoever changed it: the page's own copies, cuts and writes are heard that way too, rather than from the copy and cut actions' own steps. Its `changeId` is the system clipboard's change count, not hashed with the document's storage key: there are no other sites' documents to keep it from correlating. "Permission to read from the clipboard" is the editor client's `CanPaste`.
- A script may copy and cut with `execCommand()` while its window has a transient activation, unless the editor client's `CanCopyCut` says otherwise: the specification allows it to "a scripting thread which is allowed to show a popup", which HTML no longer defines, and which `window.open()` now takes to mean a transient activation, as Chrome does. Pasting needs the editor client's `CanPaste`.
- A script's `execCommand("cut")` or `execCommand("paste")` where nothing can be cut, or there's nowhere to paste, returns false without firing its event, as in Chrome: the command isn't enabled. The specification fires the event, then returns false. `copy` and `cut` events aren't fired in a password field, whose text can't be copied, as in Chrome.
- A paste's HTML from another origin is parsed, sanitized and serialized, but its relative URLs aren't resolved against its source URL, and references to local files aren't made `cid:` URLs: the system clipboard's source URL isn't read, and pasted files are given as files. The page's own HTML is given as it wrote it.
- `write()` leaves out a type with no well-known format that isn't a web custom format (`text/uri-list`, which is an optional data type), rather than writing nothing: the specification's write blobs and option to the clipboard aborts.
- Files on the system clipboard are a representation the Clipboard API doesn't name (`FileDrop` on Windows, its data the paths): a paste's `DataTransfer` lists them as `text/uri-list` and `files`, as in Chrome.
- What a page sets in a copy or cut other than text, HTML and the well-known types is written as one private representation of custom data, which only pages of the same origin read back ("left to the implementation" by step 1b.iii of write content to the clipboard); Chrome does the same with its own format. Clearing such a type from the system clipboard (step 2a.ii) writes the custom data again without it.

### From Chrome

- Turning `designMode` on puts a caret at the start of the document and focuses the document element, as the specification says, so typing can start straight away. Chrome leaves the selection and the focus where they are.
- In design mode, `isContentEditable` and `:read-write` say what can be edited: they're false inside `contenteditable=false` and in shadow trees, where Chrome reports true for both although typing there does nothing.
- There's no find in page: no text match markers or scrollbar tick marks for matches, no forward-only scrolling to them, and a match in a closed `<details>` or `hidden=until-found` content doesn't reveal it.
- There's no spelling or grammar checking: no text checker, autocorrection or document markers, so `::spelling-error` and `::grammar-error` highlights are never painted. Nor are the platform's text services built in: dictation, Writing Tools, text extraction, app highlights, image overlays (text recognised in images) and the kill ring and mark.
- There are no mail blockquotes: a `<blockquote type=cite>` is edited like any other block (no breaking out of quotes on Enter or paste, no `InsertNewlineInQuotedContent` command), and pasted `Apple-style-span` and `Apple-paste-as-quotation` markup gets no special treatment.
- Chrome's `getClientRects` reports an inline box's pieces separately around bidi-reordered content; Krystal.Web reports one rect where they're on one line.
- There are no `beforecopy`, `beforecut` or `beforepaste` events, which aren't standard (Internet Explorer's, kept by Chrome): whether the Copy, Cut and Paste commands are enabled depends on the selection alone, so a page can't enable them for content with no selection.
- A click in an editing host whose `selectstart` is cancelled leaves the selection empty, as in WebKit; Chrome still focuses the host with a caret at its start.
- `getSelection()` reports a selection in a shadow tree as the specification says, not retargeted to the shadow host as Chrome does: its `anchorNode` and `focusNode` are null, `rangeCount` is 0, `type` is "None" and `getRangeAt` throws, while `isCollapsed` and `toString()` describe the selection itself and `getComposedRanges()` finds it in the shadow roots it's given. So while a text field has focus, the selection in it is read from the field (`selectionStart`, `selectionEnd`, `selectionDirection`), not from `getSelection()`.

## Input and events

### From the specs

- While the window doesn't have system focus, moving the focus fires no `focus`, `blur`, `focusin` or `focusout` events at elements, as in Chrome (`Element::DispatchFocusEvent`): the focused element gets `focus` and `focusin` when the window gets system focus. The focus update steps fire them regardless, as WebKit does.
- `window.focus()` asks the host (`WebClient::Focus`) and keeps the focused element, as browsers do, rather than running the specification's focusing steps on the viewport.
- The old focused element loses focus before the `blur` events fire, as in browsers (the specification designates the new area only before `focus`), so blur handlers see the viewport focused.
- `:focus-visible` uses a heuristic: `focus()` shows it unless the latest focus change was a click or `focusVisible` says otherwise, and text fields, selects and editable elements always show it.
- Transient user activation lasts 5 s (`Window::TransientActivationDuration`) of the host's time, so it pauses with the engine.
- `pointerrawupdate` fires in every document, where it's only for secure contexts, as there are no origins. It fires just before the `pointermove` of each move, not sooner or more often, since the host's moves aren't delayed or coalesced into `pointermove`s.
- A pointer lock request needs the window's transient activation, so it may come from a timer up to five seconds after a press or key.
- Event timestamps aren't coarsened, where High Resolution Time coarsens them (Chrome to 100 µs): without script there are no timing attacks to guard against.

### From Chrome

- A cursor image (`cursor: url()`, up to 128 CSS pixels each way, as in Chrome) is shown wherever the mouse is. Chrome falls back to the next cursor when a large one would reach out of the page's visible content, so as not to cover its own UI; a C++ application has no browser UI to protect, and a game's cursor shouldn't change near the window's edge.
- A range takes a touch that first moves along it (`SliderContainerElement::HandleTouchEvent`), as Chrome does, but a slider with any transform (or `rotate`, `scale`, `translate` or `offset-path`) takes moves in every direction, where Chrome does so only for a rotation.
- The `focus` and `blur` events at the window are composed `FocusEvent`s with a `view`, as the specification says. Chrome fires a plain `Event` that isn't composed.
- `beforeinput` and `input` have the window as their `view`, as UI Events says; Chrome's is null.
- After a scroll, the hovered element follows the content under a still mouse when a fake mouse move fires, 100 ms later (250 ms once handling a mouse move has taken over 10 ms), as in WebKit; Chrome updates hover in the next frames. Fake moves carry the modifier keys of the latest mouse or keyboard event and are skipped while the page is hidden, but a page whose view isn't focused still gets them, as it does real mouse moves.

## Accessibility

### From Chrome

- Which objects are in the tree and their roles follow WebKit's rules rather than Chrome's (for instance, text-level elements like `span`, `em` and `strong` with no name or ARIA attributes are left out, their text becoming their parent's, and a `div` with inline content is a generic object).
- ARIA trees are repaired as WebKit does: a `tree` whose children aren't all tree items (or groups of them) is a generic object, a `treeitem` outside a tree loses its role, and inside a tree only tree items, their content and text are exposed.
- An `<img>` showing an SVG document with something to expose (a title, description, text, role or label) is an SVG root whose children are that document's objects, as in WebKit; Chrome exposes such an image as a plain image. Unlike WebKit, the SVG document's objects stay in its own cache (`AXRenderObject::RemoteSVGRoot`), its root pointing back to the image, and they're hit by their bounds, as the image's document has no view of its own.

## Loading, navigation and history

### From the specs

- Everything is decoded as UTF-8, and other encodings aren't planned: documents (through `DocumentWriter`), SVG documents loaded for `<use>`, style sheets and linked text, with BOMs removed, sequences split across chunks kept and invalid bytes replaced. Encoding sniffing and the prescan, a `<meta charset>` or `http-equiv="Content-Type"` met while parsing, the request's and response's encodings, `@charset`, `<link charset>` and an XML document's encoding declaration (recorded but not followed) are all ignored, and form submissions are UTF-8 whatever their `accept-charset` (a hidden `_charset_` input's value is always `UTF-8`). With no other encoding, no display string is modified by one: backslashes are never shown as yen signs because of an encoding. They are shown as yen signs only in text whose first font family draws them so (MS Gothic, MS Mincho, Meiryo and their Japanese names), as WebKit does; text taken from a range keeps the backslashes only with `TextIteratorBehavior::EmitsTextsWithoutTranscoding`. A host with text in another encoding converts it to UTF-8 before handing it to Krystal.Web. So no document is visually ordered (the ISO-8859-8 encoding's visual Hebrew): text is always in logical order, and there's no internal property or bidi override for visual order.
- Krystal.Web doesn't navigate by itself: following a link and submitting a form hand the navigation to the host, which loads what it wants. A form's entries reach the host unencoded, with the form's encoding type: Krystal.Web runs none of the encoding algorithms, so a `GET` submission's URL is the action without the entries as its query, and a `mailto:` action isn't given a body.
- Dropping a URL on a page that doesn't take it loads nothing, where browsers load the dropped URL.
- Sticky activation isn't carried over to the next document of a same-origin navigation, reload or traversal (apply the history step): there are no origins to compare, so each document's window starts without it.
- The CSS `crossorigin()` URL modifier is parsed but sets no request mode or credentials, as there's no network. Only a link to a fragment of the document in its own browsing context navigates, within the document.
- There is no session history: no `History`, `Navigation` or `Location` (`window.location`, `document.location`), no back/forward cache (`pageshow` and `pagehide` are never persisted), and no `popstate`, `hashchange`, `beforeunload` or `BeforeUnloadEvent`. `<meta http-equiv=refresh>` is ignored.
- A response of a type that's neither HTML, XML, text nor a supported image (one the specification would hand off to other software, or download, or play as media) is loaded as an HTML document of that type.
- In quirks mode, a fragment finds an `a` element by its `name` ASCII case-insensitively (`Document::FindAnchor`).
- The window has only what a C++ application uses: no `navigator` (nor `clientInformation`, plugins or protocol handlers), `screen`, bars (`locationbar` and the others), `status`, `external`, `name`, `open()`, `close()`, `closed`, `stop()`, `opener`, `top`, `parent`, `frames`, `length`, `frameElement`, `window`, `self`, user prompts (`alert()`, `confirm()`, `prompt()`), `print()` (nor `beforeprint` and `afterprint`), window geometry (`moveTo()`, `resizeTo()`, `screenX`, `outerWidth` and the others), `postMessage()` (nor `MessageEvent`), `reportError()` (nor `ErrorEvent`), `atob()`/`btoa()`, `origin`, `isSecureContext`, `crossOriginIsolated`, `originAgentCluster` or `navigator.userActivation`. Nor are there `online`, `offline`, `languagechange`, `message`, `messageerror`, `pageswap`, `pagereveal` or the gamepad events, or their handlers. The user activation itself is kept.
- A `ResizeObserver` loop that leaves notifications undelivered reports no error, as there's no script error reporting.
- There's no Gamepad API: the host reads pads itself (Krystal.Booey's `View::GamepadInput` drives focus navigation with them).
- A document's visibility state is its page's (hidden without one), so `visibilityState` changes as soon as the host shows or hides the page and `visibilitychange` follows in a task (`Document::VisibilityStateChanged`); the specification sets the state in that task. An unloaded document is hidden for good, and its `visibilitychange` fires straight away (`Document::SetVisibilityHiddenDueToDismissal`). There is no `VisibilityStateEntry`, as there's no performance timeline, and no screen orientation change steps, as there's no screen orientation.
- There's no `setTimeout()` or `setInterval()`: C++ code starts document timers (`Document::StartTimer` and `StartRepeatingTimer`), whose handle stops the timer when it's destroyed. They run as tasks on the timer task source and wait while the document is suspended, but have no IDs or nesting clamp, and a repeating timer fires at a fixed rate.
- Animation frame callbacks are given the frame's timestamp rounded to whole milliseconds.
- DOM timestamps are the host's time since the window's time origin, so they pause and scale with the engine.
- There's no `requestIdleCallback()`: the host runs its own idle work between frames.
- There are no text fragments: a URL's `:~:` is part of its fragment like any other text, so `#:~:text=` links don't find, highlight or scroll to text. `::target-text` styles the text the host marks in `Document::FragmentHighlightRegistry()`.
- `net::Url` has no encoding override, so queries are always UTF-8 percent-encoded. URL lives in Krystal.Net, whose IDNA (`text::DomainToASCII`) uses vcpkg's ICU (Unicode 17), so `tests/Krystal.Net.Tests/tests/WPT.cpp` expects the `IdnaTestV2.json` cases with U+32931 and U+32B9A to be valid where the data expects a V7 failure, because Unicode 17 assigned those code points.

### From Chrome

- A file's type comes from its extension through Krystal.Net's built-in table of common types (`net::MimeTypeRegistry::MimeTypeForExtension`, after Chrome's own mappings), for `File.type` and for files Krystal.Booey loads. Chrome also asks the operating system (the registry's content types on Windows) for extensions its table lacks; Krystal.Web gives those no type.
- Layout is scheduled as soon as the document has a body and the style sheets before it have loaded (`Document::ShouldScheduleLayout`). Browsers also hold scheduled layouts back until the page has enough text or image pixels to show (WebKit's visually non-empty state), so as not to paint a half-loaded page; the host pushes Krystal.Web its content, so that would only delay the first paint.
