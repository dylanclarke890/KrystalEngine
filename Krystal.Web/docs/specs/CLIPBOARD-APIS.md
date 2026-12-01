# Clipboard API and events review checklist

Generated from <https://w3c.github.io/clipboard-apis/> (the 2026-06-24 draft) on 2026-11-28 by `Krystal.Web/tools/spec_checklist.py`: 31 algorithms. Regenerating keeps each section's status line and the `>` notes under it, and each algorithm's checkbox and the `>` notes under it. `python Krystal.Web/tools/spec_status.py clipboard-apis` reports where each algorithm is implemented and tested.

Reviewing a section: find each algorithm's implementation (its `@see` link), label its steps as below (`// 1.`, `// 1a.`, `// 1a.i.` with the step's text), fix or record divergences (a step left out on purpose as `// 3. (Skipped: <reason>.)` with a `DIFFERENCES.md` entry, a bug as a `// FIXME:`, a `[!shouldfail]` test and a `KNOWN-ISSUES.md` entry), tag the tests that cover it (`[clipboard-apis:<anchor>]`), tick it, and set the section's status. A section without algorithms still has definitions and requirements to check against the code: note where they live in `>` lines under its status, and tag their tests with the definition's or the section's anchor.

Statuses: `unreviewed`, `in review`, `reviewed (<date>)`, `n/a (<reason>)`, and `outdated (<status>)` for a section whose algorithms changed in the specification since: regenerating unticks a changed algorithm with a `> changed since` note, and notes one that's gone with `> removed since`, for the section to be reviewed again. An algorithm is ticked once it's reviewed; one that doesn't apply is ticked with a `> n/a: <reason>` note. `python Krystal.Web/tools/spec_status.py clipboard-apis --tick <section anchor>` ticks a section's algorithms and sets its status.

## [Abstract](https://w3c.github.io/clipboard-apis/#abstract)

Status: n/a (front matter)

## [Status of this document](https://w3c.github.io/clipboard-apis/#sotd)

Status: n/a (front matter)

## [1. Introduction](https://w3c.github.io/clipboard-apis/#secintro)

Status: n/a (non-normative)

## [2. Use Cases](https://w3c.github.io/clipboard-apis/#Cases)

Status: n/a (non-normative)

### [2.1. Changing Default Clipboard Operations](https://w3c.github.io/clipboard-apis/#change-default-clipboard-ops)

Status: n/a (non-normative)

### [2.2. Remote Clipboard Synchronization](https://w3c.github.io/clipboard-apis/#remote-clipboard-sync)

Status: n/a (non-normative)

### [2.3. Trigger Clipboard Actions](https://w3c.github.io/clipboard-apis/#trigger-clipboard-actions)

Status: n/a (non-normative)

## [3. Terminology](https://w3c.github.io/clipboard-apis/#terminolofy)

Status: reviewed (2026-11-29)
> Editable context: Editor::CanCut and CanPaste (a selection in editable content).
<!-- definitions: editable-context -->

## [4. Model](https://w3c.github.io/clipboard-apis/#model)

Status: reviewed (2026-11-29)
> SystemClipboard.hpp: the system clipboard data, items, representations and change count, which Krystal.Booey passes to PAL.
<!-- definitions: system-clipboard system-clipboard-data system-clipboard-item system-clipboard-representation system-clipboard-representation-name system-clipboard-representation-data clipboard-change-count -->

## [5. Clipboard Events](https://w3c.github.io/clipboard-apis/#clipboard-events-and-interfaces)

Status: n/a (heading only)

### [5.1. Clipboard event interfaces](https://w3c.github.io/clipboard-apis/#clipboard-event-interfaces)

Status: reviewed (2026-11-29)
> ClipboardEvent.hpp: ClipboardEvent and ClipboardEventInit.
<!-- definitions: clipboardeventinit-clipboarddata clipboardevent-clipboarddata -->

### [5.2. Clipboard events](https://w3c.github.io/clipboard-apis/#clipboard-event-definitions)

Status: n/a (heading only)

#### [5.2.1. The clipboardchange event](https://w3c.github.io/clipboard-apis/#clipboard-event-clipboardchange)

Status: n/a (heading only)

##### [5.2.1.1. To fire a clipboardchange event](https://w3c.github.io/clipboard-apis/#h-fire-clipboardchange-event)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::FireClipboardChangeEvent; hosts call it as the system clipboard changes (DIFFERENCES.md).
<!-- definitions: document-clipboardchange-pending-flag -->

- [x] [fire a clipboardchange event](https://w3c.github.io/clipboard-apis/#fire-a-clipboardchange-event) — To fire a clipboardchange event given a Document document:
  - 1. If document does not have sticky activation and document does not have permission to read from the clipboard, then return.
  - 2. Let global be document’s relevant global object.
  - 3. If document has system focus:
    - 3a. Let types be a list of mandatory data types available on the system clipboard.
    - 3b. Let changeId be the result of running generate a changeId given document.
    - 3c. Let eventInit be a new ClipboardChangeEventInit dictionary with its types member set to types and its changeId member set to changeId.
    - 3d. Fire an event named clipboardchange at global, using ClipboardChangeEvent, with eventInit.
  - 4. If document does not have system focus:
    - 4a. Set document’s clipboardchange pending flag to true.

##### [5.2.1.2. Document focus steps](https://w3c.github.io/clipboard-apis/#h-document-focus-steps)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::DocumentGainedSystemFocus, from FocusAlgorithms::SystemFocusChanged; ClipboardChangeEvent.hpp.
<!-- definitions: clipboardchangeeventinit-types clipboardchangeeventinit-changeid clipboardchangeevent-types clipboardchangeevent-changeid -->

- [x] [When a Document document gains system focus](https://w3c.github.io/clipboard-apis/#h-document-focus-steps) — When a Document document gains system focus:
  - 1. If document’s clipboardchange pending flag is true:
    - 1a. Set document’s clipboardchange pending flag to false.
    - 1b. Let types be a list of mandatory data types available on the system clipboard.
    - 1c. Let changeId be the result of running generate a changeId given document.
    - 1d. Let eventInit be a new ClipboardChangeEventInit dictionary with its types member set to types and its changeId member set to changeId.
    - 1e. Let global be document’s relevant global object.
    - 1f. Fire an event named clipboardchange at global, using ClipboardChangeEvent, with eventInit.

##### [5.2.1.3. ClipboardChangeEvent constructor steps](https://w3c.github.io/clipboard-apis/#h-clipboardchange-event-steps)

Status: reviewed (2026-11-29)
> ClipboardChangeEvent.cpp.

- [x] [ClipboardChangeEvent(type, eventInitDict) (ClipboardChangeEvent)](https://w3c.github.io/clipboard-apis/#clipboardchangeevent-clipboardchangeevent-type-eventinitdict) — The ClipboardChangeEvent(type, eventInitDict) constructor steps are:
  - 1. Set this.types to a clone of eventInitDict["types"].
  - 2. Set this.changeId to eventInitDict["changeId"].

##### [5.2.1.4. ChangeId Generation](https://w3c.github.io/clipboard-apis/#h-changeid-generation)

Status: reviewed (2026-11-29)
> GenerateClipboardChangeId in ClipboardAlgorithms.cpp: the change count, unhashed (DIFFERENCES.md).

- [x] [generate a changeId](https://w3c.github.io/clipboard-apis/#generate-a-changeid) — To generate a changeId for a Document document:
  - 1. Let globalChangeId be a user agent-specific unique identifier representing the current state of the system clipboard. This identifier changes each time the system clipboard is modified, and is reset when the user agent restarts.
  - 2. Let storageKey be the result of running obtain a storage key for non-storage purposes given document’s relevant settings object.
  - 3. Let storageKeyBytes be some user agent-specific binary representation of storageKey.
  - 4. Let hashedValue be the result of applying a cryptographic hash function (such as SHA-256) to the concatenation of globalChangeId (as bytes) and storageKeyBytes.
  - 5. Return a 128-bit integer derived from hashedValue (for example, by taking the first 128 bits of the hash output).

#### [5.2.2. The copy event](https://w3c.github.io/clipboard-apis/#clipboard-event-copy)

Status: reviewed (2026-11-29)
> Editor::Copy; a synthetic copy event has no pasteboard.

#### [5.2.3. The cut event](https://w3c.github.io/clipboard-apis/#clipboard-event-cut)

Status: reviewed (2026-11-29)
> Editor::Cut; a synthetic cut event has no pasteboard.

#### [5.2.4. The paste event](https://w3c.github.io/clipboard-apis/#clipboard-event-paste)

Status: reviewed (2026-11-29)
> Editor::Paste: the event fires before anything is inserted, and outside editable content too.

### [5.3. Integration with other scripts and events](https://w3c.github.io/clipboard-apis/#integration-with-other-scripts-and-events)

Status: n/a (heading only)

#### [5.3.1. Event handlers that are allowed to modify the clipboard](https://w3c.github.io/clipboard-apis/#allow-modify-clipboard)

Status: reviewed (2026-11-29)
> DefaultValueForSupportedCopyCut in EditorCommand.cpp: a transient activation, or the editor client's CanCopyCut (DIFFERENCES.md).

#### [5.3.2. Event handlers that are allowed to read from clipboard](https://w3c.github.io/clipboard-apis/#allow-read-clipboard)

Status: reviewed (2026-11-29)
> SupportedPaste in EditorCommand.cpp: only the editor client's CanPaste.

#### [5.3.3. Integration with rich text editing APIs](https://w3c.github.io/clipboard-apis/#integration-with-rich-text-editing)

Status: reviewed (2026-11-29)
> ExecuteCopy, ExecuteCut and ExecutePaste in EditorCommand.cpp return the actions' results.

- [x] [These are the steps to follow when triggering copy, cut or paste actions throug…](https://w3c.github.io/clipboard-apis/#integration-with-rich-text-editing) — These are the steps to follow when triggering copy, cut or paste actions through a scripting API:
  - 1. Execute the corresponding action synchronously.
  - 2. Use the action’s return value as the return value for the API call.

#### [5.3.4. Interaction with other events](https://w3c.github.io/clipboard-apis/#otherevents)

Status: reviewed (2026-11-29)
> Copying fires no input events; a cut or paste fires its editing's.

#### [5.3.5. Event listeners that modify selection or focus](https://w3c.github.io/clipboard-apis/#selection-mod)

Status: reviewed (2026-11-29)
> The actions read the selection after their events.

## [6. Clipboard Event API](https://w3c.github.io/clipboard-apis/#clipboard-event-api)

Status: n/a (heading only)

### [6.1. Overriding the copy event](https://w3c.github.io/clipboard-apis/#override-copy)

Status: reviewed (2026-11-29)
> A cancelled copy writes its data (ClipboardAlgorithms::FireClipboardEvent).

### [6.2. Overriding the cut event](https://w3c.github.io/clipboard-apis/#override-cut)

Status: reviewed (2026-11-29)
> A cancelled cut writes its data and leaves the document.

### [6.3. Overriding the paste event](https://w3c.github.io/clipboard-apis/#override-paste)

Status: reviewed (2026-11-29)
> A cancelled paste inserts nothing; its data is read-only.

### [6.4. Mandatory data types](https://w3c.github.io/clipboard-apis/#mandatory-data-types-x)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::IsMandatoryDataType and OsSpecificWellKnownFormat.

#### [6.4.1. Reading from the clipboard](https://w3c.github.io/clipboard-apis/#reading-from-clipboard)

Status: reviewed (2026-11-29)
> Pasteboard and ClipboardItem read text/plain, text/html and image/png; images on the system clipboard aren't read by paste events yet (FIXME in Pasteboard.cpp).

#### [6.4.2. Writing to the clipboard](https://w3c.github.io/clipboard-apis/#writing-to-clipboard)

Status: reviewed (2026-11-29)
> Pasteboard and WriteBlobsAndOptionToClipboard write them under their OS names.

### [6.5. Optional data types](https://w3c.github.io/clipboard-apis/#optional-data-types-x)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::IsOptionalDataType: text/uri-list, image/svg+xml and web custom formats.

### [6.6. Unsanitized data types](https://w3c.github.io/clipboard-apis/#unsanitized-data-types-x)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::IsOptionalUnsanitizedDataType: text/html.
<!-- definitions: optional-unsanitized-data-types -->

## [7. Asynchronous Clipboard API](https://w3c.github.io/clipboard-apis/#async-clipboard-api)

Status: n/a (heading only)

### [7.1. Navigator Interface](https://w3c.github.io/clipboard-apis/#navigator-interface)

Status: reviewed (2026-11-29)
> There's no navigator: Window::GetClipboard() (DIFFERENCES.md).

#### [7.1.1. clipboard](https://w3c.github.io/clipboard-apis/#h-navigator-clipboard)

Status: reviewed (2026-11-29)
> Window::GetClipboard(), made when first asked for.

### [7.2. ClipboardItem Interface](https://w3c.github.io/clipboard-apis/#clipboard-item-interface)

Status: reviewed (2026-11-29)
> ClipboardItem.hpp/.cpp.
<!-- definitions: clipboard-item list-of-representations representation representation-mime-type representation-iscustom representation-data web-custom-format presentation-style clipboarditem-clipboard-item clipboarditem-types-array clipboarditem-clipboard-change-count-at-read clipboarditem-originating-system-clipboard-item clipboarditem-unsanitized-mime-types clipboarditem-representations-with-resolvers -->

- [x] [create a ClipboardItem object](https://w3c.github.io/clipboard-apis/#create-a-clipboarditem-object) — To create a ClipboardItem object, given a clipboard item clipboardItem and a Realm realm, run these steps:
  - 1. Let clipboardItemObject be a new ClipboardItem with realm.
  - 2. Set clipboardItemObject’s clipboard item to clipboardItem.

- [x] [ClipboardItem.new ClipboardItem(items, options)](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-clipboarditem) — The new ClipboardItem(items, options) constructor steps are:
  - 1. If items is empty, then throw a TypeError.
  - 2. If options is empty, then set options["presentationStyle"] = "unspecified".
  - 3. Set this’s clipboard item to a new clipboard item.
  - 4. Set this’s clipboard item’s presentation style to options["presentationStyle"].
  - 5. Let types be a list of DOMString.
  - 6. For each (key, value) in items:
    - 6a. Let representation be a new representation.
    - 6b. Let isCustom be false.
    - 6c. If key starts with `"web "` prefix, then
      - 6c.i. Remove `"web "` prefix and assign the remaining string to key.
      - 6c.ii. Set isCustom true
    - 6d. Set representation’s isCustom flag to isCustom.
    - 6e. Let mimeType be the result of parsing a MIME type given key.
    - 6f. If mimeType is failure, then throw a TypeError.
    - 6g. If this’s clipboard item’s list of representations contains a representation whose MIME type is mimeType and whose [representation/isCustom] is isCustom, then throw a TypeError.
    - 6a. Set representation’s MIME type to mimeType.
    - 6b. Set representation’s data to value.
    - 6c. Append representation to this’s clipboard item’s list of representations.
    - 6d. Let mimeTypeString be the result of serializing a MIME type with mimeType.
    - 6e. If isCustom is true, prefix mimeTypeString with `"web "`.
    - 6f. Add mimeTypeString to types.
  - 7. Set this’s types array to the result of running create a frozen array from types.

#### [7.2.1. presentationStyle](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-presentationstyle)

Status: reviewed (2026-11-29)
> ClipboardItem::PresentationStyle.

- [x] [The presentationStyle getter steps](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-presentationstyle) — The presentationStyle getter steps are to return this’s clipboard item’s presentation style.

#### [7.2.2. types](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-types)

Status: reviewed (2026-11-29)
> ClipboardItem::Types.

- [x] [The types getter steps](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-types) — The types getter steps are to return this’s types array.

#### [7.2.3. getType(type)](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-gettype)

Status: reviewed (2026-11-29)
> ClipboardItem::GetType and ReadFromSystemClipboard: in-parallel steps run at once (DIFFERENCES.md).

- [x] [This method must run the below steps](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-gettype) — This method must run the below steps:
  - 1. Let realm be this’s relevant realm.
  - 2. Let isCustom be false.
  - 3. If type starts with `"web "` prefix, then:
    - 3a. Remove `"web "` prefix and assign the remaining string to type.
    - 3b. Set isCustom to true.
  - 4. Let mimeType be the result of parsing a MIME type given type.
  - 5. If mimeType is failure, then throw a TypeError.
  - 6. Let itemTypeList be this’s clipboard item’s list of representations.
  - 7. Let p be a new promise in realm.
  - 8. For each representation in itemTypeList:
    - 8a. If representation’s MIME type is mimeType and representation’s isCustom is isCustom, then:
      - 8a.i. If this’s clipboard change count at read is not null, and the current clipboard change count is not equal to this’s clipboard change count at read, then reject p with an "InvalidStateError" DOMException in realm, and return p.
      - 8a.ii. If this’s clipboard change count at read is not null, then:
        - 8a.ii.A. Let key be mimeType’s essence. If isCustom is true, prefix key with `"web "`.
        - 8a.ii.B. If this’s representations with resolvers[key] exists, then return this’s representations with resolvers[key].
        - 8a.ii.C. Set this’s representations with resolvers[key] to p.
        - 8a.ii.D. Run the following steps in parallel:
          - 8a.ii.D.1. Let clipboardItem be this’s originating system clipboard item.
          - 8a.ii.D.2. If clipboardItem is null, then queue a global task on the clipboard task source, given realm’s global object, to reject p with an "InvalidStateError" DOMException in realm, then abort these steps.
          - 8a.ii.D.3. If isCustom is true, then:
            - 8a.ii.D.3a. Let mapName be the os specific custom map name.
            - 8a.ii.D.3b. Let mapRepresentation be the system clipboard representation in clipboardItem’s list of system clipboard representations whose name is mapName. If there is no such system clipboard representation, then queue a global task on the clipboard task source, given realm’s global object, to reject p with a "NotFoundError" DOMException in realm, then abort these steps.
            - 8a.ii.D.3c. Let webCustomFormatMapString be the JSON string deserialized from mapRepresentation’s data.
            - 8a.ii.D.3d. Let osFormatName be the value in webCustomFormatMapString whose key matches mimeType serialized.
            - 8a.ii.D.3e. If osFormatName is not found, then queue a global task on the clipboard task source, given realm’s global object, to reject p with a "NotFoundError" DOMException in realm, then abort these steps.
          - 8a.ii.D.4. Else, let osFormatName be the result of running os specific well-known format given mimeType.
          - 8a.ii.D.5. Let clipboardRepresentation be the system clipboard representation in clipboardItem’s list of system clipboard representations whose name is osFormatName. If there is no such system clipboard representation, then queue a global task on the clipboard task source, given realm’s global object, to reject p with a "NotFoundError" DOMException in realm, then abort these steps.
          - 8a.ii.D.6. Let rawData be clipboardRepresentation’s data.
          - 8a.ii.D.7. Let cleanData be a copy of rawData.
          - 8a.ii.D.8. If mimeType’s essence is in this’s unsanitized MIME types and mimeType’s essence is in the optional unsanitized data types list, then do nothing.
          - 8a.ii.D.9. Else, if mimeType’s essence is not "image/png", the user agent MAY sanitize cleanData.
          - 8a.ii.D.10. Let blob be a Blob whose type is mimeType serialized and whose underlying byte sequence is cleanData.
          - 8a.ii.D.11. Queue a global task on the clipboard task source, given realm’s global object, to resolve p with blob.
        - 8a.ii.A. Return p.
      - 8a.iii. Let representationDataPromise be the representation’s data.
      - 8a.iv. React to representationDataPromise:
        - 8a.iv.A. If representationDataPromise was fulfilled with value v, then:
          - 8a.iv.A.1. If v is a DOMString, then follow the below steps:
            - 8a.iv.A.1a. Let dataAsBytes be the result of UTF-8 encoding v.
            - 8a.iv.A.1b. Let blobData be a Blob created using dataAsBytes with its type set to mimeType, serialized.
            - 8a.iv.A.1c. Resolve p with blobData.
          - 8a.iv.A.2. If v is a Blob, then follow the below steps:
            - 8a.iv.A.2a. Resolve p with v.
        - 8a.iv.B. If representationDataPromise was rejected, then:
          - 8a.iv.B.1. Reject p with "NotFoundError" DOMException in realm.
      - 8a.v. Return p.
  - 9. Reject p with "NotFoundError" DOMException in realm.
  - 10. Return p.

#### [7.2.4. supports(type)](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-supports)

Status: reviewed (2026-11-29)
> ClipboardItem::Supports.

- [x] [This method must run the below steps](https://w3c.github.io/clipboard-apis/#dom-clipboarditem-supports) — This method must run the below steps:
  - 1. If type is in mandatory data types or optional data types, then return true.
  - 2. If not, then return false.

### [7.3. Clipboard Interface](https://w3c.github.io/clipboard-apis/#clipboard-interface)

Status: reviewed (2026-11-29)
> Clipboard.hpp/.cpp; html::TaskSource::Clipboard.
<!-- definitions: clipboard-items clipboard-task-source -->

#### [7.3.1. read(formats)](https://w3c.github.io/clipboard-apis/#dom-clipboard-read)

Status: reviewed (2026-11-29)
> Clipboard::Read (DIFFERENCES.md).

- [x] [7.3.1. read(formats)](https://w3c.github.io/clipboard-apis/#dom-clipboard-read) — 7.3.1. read(formats)
  - 1. Let realm be this’s relevant realm.
  - 2. Let p be a new promise in realm.
  - 3. If formats is not empty, then:
    - 3a. For each format in formats["unsanitized"]:
      - 3a.i. If format is not in optional unsanitized data types, then reject p with format "NotAllowedError" DOMException in realm.
  - 4. Run the following steps in parallel:
    - 4a. Let r be the result of running check clipboard read permission.
    - 4b. If r is false, then:
      - 4b.i. Queue a global task on the permission task source, given realm’s global object, to reject p with "NotAllowedError" DOMException in realm.
      - 4b.ii. Abort these steps.
    - 4c. Let data be the system clipboard data.
    - 4d. Let snapshotChangeCount be the current clipboard change count.
    - 4e. Let items be a sequence of ordered maps, each entry having keys "item" (a clipboard item) and "originating" (a system clipboard item or null).
    - 4f. For each systemClipboardItem in data:
      - 4f.i. Let item be a new clipboard item.
      - 4f.ii. For each systemClipboardRepresentation in systemClipboardItem:
        - 4f.ii.A. Let mimeType be the result of running the well-known mime type from os specific format algorithm given systemClipboardRepresentation’s name.
        - 4f.ii.B. If mimeType is null, continue this loop.
        - 4f.ii.C. Let representation be a new representation.
        - 4f.ii.D. Set representation’s MIME type to mimeType.
        - 4f.ii.E. Set representation’s data to a new promise in realm.
        - 4f.ii.F. Append representation to item’s list of representations.
      - 4f.iii. If item’s list of representations size is greater than 0, append the ordered map «[ "item" → item, "originating" → systemClipboardItem ]» to items.
    - 4g. If items has a size > 0, then:
      - 4g.i. Let firstItem be items[0]["item"]
      - 4g.ii. Run the read web custom format algorithm given firstItem.
    - 4h. Else:
      - 4h.i. Let customItem be a new clipboard item.
      - 4h.ii. Run the read web custom format algorithm given customItem.
      - 4h.iii. If customItem’s list of representations size is greater than 0, append the ordered map «[ "item" → customItem, "originating" → null ]» to items.
    - 4i. Queue a global task on the clipboard task source, given realm’s global object, to perform the below steps:
      - 4i.i. Let clipboardItems be a sequence<ClipboardItem>.
      - 4i.ii. For each ordered map entry of items:
        - 4i.ii.A. Let clipboardItem be the result of running the steps of create a ClipboardItem object given entry["item"] and realm.
        - 4i.ii.B. Set clipboardItem’s clipboard change count at read to snapshotChangeCount.
        - 4i.ii.C. Set clipboardItem’s originating system clipboard item to entry["originating"].
        - 4i.ii.D. If formats is not empty, set clipboardItem’s unsanitized MIME types to formats["unsanitized"].
        - 4i.ii.E. Append clipboardItem to clipboardItems.
      - 4i.iii. Resolve p with clipboardItems.
  - 5. Return p.

#### [7.3.2. readText()](https://w3c.github.io/clipboard-apis/#dom-clipboard-readtext)

Status: reviewed (2026-11-29)
> Clipboard::ReadText (DIFFERENCES.md).

- [x] [7.3.2. readText()](https://w3c.github.io/clipboard-apis/#dom-clipboard-readtext) — 7.3.2. readText()
  - 1. Let realm be this’s relevant realm.
  - 2. Let p be a new promise in realm.
  - 3. Run the following steps in parallel:
    - 3a. Let r be the result of running check clipboard read permission.
    - 3b. If r is false, then:
      - 3b.i. Queue a global task on the permission task source, given realm’s global object, to reject p with "NotAllowedError" DOMException in realm.
      - 3b.ii. Abort these steps.
    - 3c. Let data be a copy of the system clipboard data.
    - 3d. Queue a global task on the clipboard task source, given realm’s global object, to perform the below steps:
      - 3d.i. For each systemClipboardItem in data:
        - 3d.i.A. For each systemClipboardRepresentation in systemClipboardItem:
          - 3d.i.A.1. Let mimeType be the result of running the well-known mime type from os specific format algorithm given systemClipboardRepresentation’s name.
          - 3d.i.A.2. If mimeType is null, continue this loop.
          - 3d.i.A.3. Let representation be a new representation.
          - 3d.i.A.4. If representation’s MIME type essence is "text/plain", then:
            - 3d.i.A.4a. Set representation’s MIME type to mimeType.
            - 3d.i.A.4b. Let representationDataPromise be the representation’s data.
            - 3d.i.A.4c. React to representationDataPromise:
              - 3d.i.A.4c.i. If representationDataPromise was fulfilled with value v, then:
                - 3d.i.A.4c.i.A. If v is a DOMString, then follow the below steps:
                  - 3d.i.A.4c.i.A.1. Resolve p with v.
                  - 3d.i.A.4c.i.A.2. Return p.
                - 3d.i.A.4c.i.B. If v is a Blob, then follow the below steps:
                  - 3d.i.A.4c.i.B.1. Let string be the result of UTF-8 decoding v’s underlying byte sequence.
                  - 3d.i.A.4c.i.B.2. Resolve p with string.
                  - 3d.i.A.4c.i.B.3. Return p.
              - 3d.i.A.4c.ii. If representationDataPromise was rejected, then:
                - 3d.i.A.4c.ii.A. Reject p with "NotFoundError" DOMException in realm.
                - 3d.i.A.4c.ii.B. Return p.
      - 3d.ii. Reject p with "NotFoundError" DOMException in realm.
      - 3d.iii. Return p.

#### [7.3.3. write(data)](https://w3c.github.io/clipboard-apis/#dom-clipboard-write)

Status: reviewed (2026-11-29)
> Clipboard::Write and ClipboardWrite.

- [x] [7.3.3. write(data)](https://w3c.github.io/clipboard-apis/#dom-clipboard-write) — 7.3.3. write(data)
  - 1. Let realm be this’s relevant realm.
  - 2. Let p be a new promise in realm.
  - 3. Run the following steps in parallel:
    - 3a. Let r be the result of running check clipboard write permission.
    - 3b. If r is false, then:
      - 3b.i. Queue a global task on the permission task source, given realm’s global object, to reject p with "NotAllowedError" DOMException in realm.
      - 3b.ii. Abort these steps.
    - 3c. Queue a global task on the clipboard task source, given realm’s global object, to perform the below steps:
      - 3c.i. Let itemList and cleanItemList be an empty sequence<Blob>.
      - 3c.ii. Let dataList be a sequence<ClipboardItem>.
      - 3c.iii. If data’s size is greater than 1, and the current operating system does not support multiple native clipboard items on the system clipboard, then add data[0] to dataList, else, set dataList to data.
      - 3c.iv. For each clipboardItem in dataList:
        - 3c.iv.A. For each representation in clipboardItem’s clipboard item’s list of representations:
          - 3c.iv.A.1. Let representationDataPromise be the representation’s data.
          - 3c.iv.A.2. React to representationDataPromise:
            - 3c.iv.A.2a. If representationDataPromise was fulfilled with value v, then:
              - 3c.iv.A.2a.i. If v is a DOMString, then follow the below steps:
                - 3c.iv.A.2a.i.A. Let dataAsBytes be the result of UTF-8 encoding v.
                - 3c.iv.A.2a.i.B. Let blobData be a Blob created using dataAsBytes with its type set to representation’s MIME type.
                - 3c.iv.A.2a.i.C. Add blobData to itemList.
              - 3c.iv.A.2a.ii. If v is a Blob, then add v to itemList.
            - 3c.iv.A.2b. If representationDataPromise was rejected, then:
              - 3c.iv.A.2b.i. Reject p with "NotAllowedError" DOMException in realm.
              - 3c.iv.A.2b.ii. Abort these steps.
        - 3c.iv.B. For each blob in itemList:
          - 3c.iv.B.1. Let type be the blob’s type.
          - 3c.iv.B.2. If type is not in the mandatory data types or optional data types list, then reject p with "NotAllowedError" DOMException in realm and abort these steps.
          - 3c.iv.B.3. Let cleanItem be an optionally sanitized copy of blob.
          - 3c.iv.B.4. If sanitization was attempted and was not successfully completed, then follow the below steps:
            - 3c.iv.B.4a. Reject p with "NotAllowedError" DOMException in realm.
            - 3c.iv.B.4b. Abort these steps.
          - 3c.iv.B.5. Append cleanItem to cleanItemList.
        - 3c.iv.C. Let option be clipboardItem’s clipboard item’s presentation style.
        - 3c.iv.D. Write blobs and option to the clipboard with cleanItemList and option.
      - 3c.v. Resolve p.
  - 4. Return p.

#### [7.3.4. writeText(data)](https://w3c.github.io/clipboard-apis/#dom-clipboard-writetext)

Status: reviewed (2026-11-29)
> Clipboard::WriteText.

- [x] [7.3.4. writeText(data)](https://w3c.github.io/clipboard-apis/#dom-clipboard-writetext) — 7.3.4. writeText(data)
  - 1. Let realm be this’s relevant realm.
  - 2. Let p be a new promise in realm.
  - 3. Run the following steps in parallel:
    - 3a. Let r be the result of running check clipboard write permission.
    - 3b. If r is false, then:
      - 3b.i. Queue a global task on the permission task source, given realm’s global object, to reject p with "NotAllowedError" DOMException in realm.
      - 3b.ii. Abort these steps.
    - 3c. Queue a global task on the clipboard task source, given realm’s global object, to perform the below steps:
      - 3c.i. Let itemList be an empty sequence<Blob>.
      - 3c.ii. Let textBlob be a new Blob created with: type attribute set to "text/plain;charset=utf-8", and its underlying byte sequence set to the UTF-8 encoding of data.
      - 3c.iii. Add textBlob to itemList.
      - 3c.iv. Let option be set to "unspecified".
      - 3c.v. Write blobs and option to the clipboard with itemList and option.
      - 3c.vi. Resolve p.
  - 4. Return p.

## [8. Clipboard Actions](https://w3c.github.io/clipboard-apis/#clipboard-actions)

Status: reviewed (2026-11-29)
> Editor::Copy, Cut and Paste; the flags are the command source and SupportedCopyCut/SupportedPaste.
<!-- definitions: script-triggered -->

- [x] [script-may-access-clipboard](https://w3c.github.io/clipboard-apis/#script-may-access-clipboard) — The script-may-access-clipboard flag is set as follows:
  - 1. If action is copy or cut and the script thread is allowed to modify the clipboard, then
    - 1a. Set the action’s script-may-access-clipboard flag
  - 2. If action is paste and the script thread is allowed to read from clipboard, then
    - 2a. Set the action’s script-may-access-clipboard flag.

### [8.1. The copy action](https://w3c.github.io/clipboard-apis/#copy-action)

Status: reviewed (2026-11-29)
> Editor::Copy.

- [x] [The copy action consists of the following steps](https://w3c.github.io/clipboard-apis/#copy-action) — The copy action consists of the following steps:
  - 1. If the script-triggered flag is set, then
    - 1a. If the script-may-access-clipboard flag is unset, then
      - 1a.i. Return false from the copy action, terminate this algorithm
  - 2. Fire a clipboard event named copy
  - 3. If the event was not canceled, then
    - 3a. Copy the selected contents, if any, to the clipboard. Implementations should create alternate text/html and text/plain clipboard formats when content in a web page is selected.
    - 3b. Fire a clipboard event named clipboardchange
  - 4. Else, if the event was canceled, then
    - 4a. Call the write content to the clipboard algorithm, passing on the DataTransferItemList list items, a clear-was-called flag and a types-to-clear list.
  - 5. Return true from the copy action

### [8.2. The cut action](https://w3c.github.io/clipboard-apis/#cut-action)

Status: reviewed (2026-11-29)
> Editor::Cut.

- [x] [The cut action consists of the following steps](https://w3c.github.io/clipboard-apis/#cut-action) — The cut action consists of the following steps:
  - 1. If the script-triggered flag is set, then
    - 1a. If the script-may-access-clipboard flag is unset, then
      - 1a.i. Return false from the cut action, terminate this algorithm
  - 2. Fire a clipboard event named cut
  - 3. If the event was not canceled, then
    - 3a. If there is a selection in an editable context where cutting is enabled, then
      - 3a.i. Copy the selected contents, if any, to the clipboard. Implementations should create alternate text/html and text/plain clipboard formats when content in a web page is selected.
      - 3a.ii. Remove the contents of the selection from the document and collapse the selection.
      - 3a.iii. Fire a clipboard event named clipboardchange
      - 3a.iv. Queue tasks to fire any events that should fire due to the modification, see § 5.3 Integration with other scripts and events for details.
    - 3b. Else, if there is no selection or the context is not editable, then
      - 3b.i. Return false
  - 4. Else, if the event was canceled, then
    - 4a. Call the write content to the clipboard algorithm, passing on the DataTransferItemList list items, a clear-was-called flag and a types-to-clear list.
    - 4b. Fire a clipboard event named clipboardchange
  - 5. Return true from the cut action

### [8.3. The paste action](https://w3c.github.io/clipboard-apis/#paste-action)

Status: reviewed (2026-11-29)
> Editor::Paste.

- [x] [The paste action consists of the following steps](https://w3c.github.io/clipboard-apis/#paste-action) — The paste action consists of the following steps:
  - 1. If the script-triggered flag is set, then
    - 1a. If script-may-access-clipboard is unset, then
      - 1a.i. Return false from the paste action, terminate this algorithm
  - 2. Fire a clipboard event named paste
  - 3. If the event was not canceled, then
    - 3a. If there is a selection or cursor in an editable context where pasting is enabled, then
      - 3a.i. Insert the most suitable content found on the clipboard, if any, into the context.
      - 3a.ii. Queue tasks to fire any events that should fire due to the modification, see § 5.3 Integration with other scripts and events for details.
    - 3b. Else
      - 3b.i. Return false
  - 4. Else, if the event was canceled
    - 4a. Return false
  - 5. Return true from the action

## [9. Permissions API Integration](https://w3c.github.io/clipboard-apis/#clipboard-permissions)

Status: n/a (no Permissions API; the checks are 9.1 and 9.2's)
<!-- definitions: dom-permissionname-clipboard-write -->

### [9.1. Clipboard read permission](https://w3c.github.io/clipboard-apis/#read-permission)

Status: n/a (heading only)

#### [9.1.1. check clipboard read permission](https://w3c.github.io/clipboard-apis/#h-clipboard-read-permission)

Status: reviewed (2026-11-29)
> Clipboard::CheckClipboardReadPermission: focus, a transient activation and the editor client's CanPaste (DIFFERENCES.md).

- [x] [9.1.1. check clipboard read permission](https://w3c.github.io/clipboard-apis/#check-clipboard-read-permission) — 9.1.1. check clipboard read permission
  - 1. Let hasGesture be true if the relevant global object of this has transient activation, false otherwise.
  - 2. If hasGesture then,
    - 2a. Return true if the current script is running as a result of user interaction with a "Paste" element created by the user agent or operating system.
  - 3. Return false.

### [9.2. Clipboard write permission](https://w3c.github.io/clipboard-apis/#write-permission)

Status: n/a (heading only)

#### [9.2.1. check clipboard write permission](https://w3c.github.io/clipboard-apis/#h-clipboard-write-permission)

Status: reviewed (2026-11-29)
> Clipboard::CheckClipboardWritePermission: focus, a transient activation and the editor client's CanCopyCut; no permissions (DIFFERENCES.md).

- [x] [9.2.1. check clipboard write permission](https://w3c.github.io/clipboard-apis/#check-clipboard-write-permission) — 9.2.1. check clipboard write permission
  - 1. Let writeWithoutGesture be the permission state of the { name: "clipboard-write", allowWithoutGesture: true } permission.
  - 2. If writeWithoutGesture is granted, then return true.
  - 3. Let hasGesture be true if the relevant global object of this has transient activation, false otherwise.
  - 4. If hasGesture then,
    - 4a. Let systemCopy be true if the current script is running as a result of user interaction with a "cut" or "copy" element created by the user agent or operating system.
    - 4b. If systemCopy is true, then return true.
    - 4c. Return the result of request permission to use the { name: "clipboard-write", allowWithoutGesture: false } permission.
  - 5. Return the result of request permission to use the { name: "clipboard-write", allowWithoutGesture: true } permission.

## [10. Security Considerations](https://w3c.github.io/clipboard-apis/#security)

Status: n/a (heading only)

### [10.1. Pasting HTML and multi-part data](https://w3c.github.io/clipboard-apis/#pasting-html)

Status: n/a (non-normative)

### [10.2. General security policies](https://w3c.github.io/clipboard-apis/#general-security-policies)

Status: reviewed (2026-11-29)
> Pasted markup is sanitized; no referenced resources are fetched for a paste's data.

### [10.3. Transcoding images](https://w3c.github.io/clipboard-apis/#image-transcode)

Status: reviewed (2026-11-29)
> Images read aren't transcoded.

### [10.4. Nuisance considerations](https://w3c.github.io/clipboard-apis/#nuisances)

Status: reviewed (2026-11-29)
> Writes replace the clipboard; at most 101 web custom formats are written.

## [11. Privacy Considerations](https://w3c.github.io/clipboard-apis/#privacy)

Status: n/a (heading only)

### [11.1. Privacy and the Clipboard Event API](https://w3c.github.io/clipboard-apis/#privacy-events)

Status: reviewed (2026-11-29)
> A clipboard event's data is made invalid after it (DataTransfer::MakeInvalidForSecurity); synthetic events have no system clipboard.

### [11.2. Privacy and the Asychronous Clipboard API](https://w3c.github.io/clipboard-apis/#privacy-async)

Status: reviewed (2026-11-29)
> The async API needs its document to have focus (Clipboard's permission checks).

#### [11.2.1. Privacy and Clipboard Permission](https://w3c.github.io/clipboard-apis/#privacy-permission)

Status: reviewed (2026-11-29)
> The async API needs a transient activation.

### [11.3. Other Privacy Concerns](https://w3c.github.io/clipboard-apis/#privacy-other)

Status: reviewed (2026-11-29)
> A script's paste needs the editor client's CanPaste.

## [12. Acknowledgements](https://w3c.github.io/clipboard-apis/#acknowledge)

Status: n/a (back matter)

## [Appendix A: Algorithms](https://w3c.github.io/clipboard-apis/#algorithms)

Status: n/a (heading only)

### [write content to the clipboard](https://w3c.github.io/clipboard-apis/#to-write-content-to-clipboard)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::WriteContentToClipboard.

- [x] [write content to the clipboard](https://w3c.github.io/clipboard-apis/#write-content-to-the-clipboard) — Input: items, a DataTransferItemList list of items to write; Input: clear-was-called, a boolean; Input: types-to-clear, a list; Output: None
  - 1. If the items list is not empty, then
    - 1a. Clear the clipboard
    - 1b. For each part in the list,
      - 1b.i. If data type is text/plain, then
        - 1b.i.A. Ensure encoding is correct per OS and locale conventions
        - 1b.i.B. Normalize line endings according to platform conventions
        - 1b.i.C. Place text on clipboard with the appropriate OS clipboard format description
      - 1b.ii. Else, if data is of a type listed in the mandatory data types list, then
        - 1b.ii.A. Place part on clipboard with the appropriate OS clipboard format description
      - 1b.iii. Else
        - 1b.iii.A. This is left to the implementation...
  - 2. Else, the items list is empty. Follow these steps to determine whether to clear the clipboard:
    - 2a. If the list of items is empty and the clear-was-called flag is true, then
      - 2a.i. If the types-to-clear list is empty, then
        - 2a.i.A. Clear the clipboard
      - 2a.ii. Else
        - 2a.ii.A. Remove types in the types-to-clear list from the clipboard in an operating system and implementation-specific way

### [write blobs and option to the clipboard](https://w3c.github.io/clipboard-apis/#to-write-blobs-to-clipboard)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::WriteBlobsAndOptionToClipboard (DIFFERENCES.md).

- [x] [write blobs and option to the clipboard](https://w3c.github.io/clipboard-apis/#write-blobs-and-option-to-the-clipboard) — Input: items, a sequence<Blob>; Input: presentationStyle, a clipboard item’s presentation style; Output: None
  - 1. Let webCustomFormats be a sequence<Blob>.
  - 2. For each item in items:
    - 2a. Let formatString be the result of running os specific well-known format given item’s type.
    - 2b. If formatString is empty then follow the below steps:
      - 2b.i. Let webCustomFormatString be the item’s type.
      - 2b.ii. Let webCustomFormat be an empty type.
      - 2b.iii. If webCustomFormatString starts with `"web "` prefix, then remove the `"web "` prefix and store the remaining string in webMimeTypeString.
      - 2b.iv. Let webMimeType be the result of parsing a MIME type given webMimeTypeString.
      - 2b.v. If webMimeType is failure, then abort all steps.
      - 2b.vi. Let webCustomFormat’s type’s essence equal to webMimeType.
      - 2b.vii. Set item’s type to webCustomFormat.
      - 2b.viii. Append webCustomFormat to webCustomFormats.
    - 2c. Let payload be the result of UTF-8 decoding item’s underlying byte sequence.
    - 2d. Insert payload and presentationStyle into the system clipboard using formatString as the native clipboard format.
  - 3. Write web custom formats given webCustomFormats.

### [os specific well-known format](https://w3c.github.io/clipboard-apis/#to-os-specific-well-known-format)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::OsSpecificWellKnownFormat.

- [x] [os specific well-known format](https://w3c.github.io/clipboard-apis/#os-specific-well-known-format) — Input: mimeType, a type; Output: wellKnownFormat, a platform specific string type. On Mac it’s NSPasteboardType, on Windows it’s LPCWSTR and Linux it’s a const char*.
  - 1. Let wellKnownFormat be an empty string.
  - 2. If mimeType’s essence is "text/plain", then On Windows, follow the convention described below: On MacOS, follow the convention described below: On Linux, ChromeOS, and Android, follow the convention described below:
    - 2a. Assign CF_UNICODETEXT to wellKnownFormat.
    - 2a. Assign NSPasteboardTypeString to wellKnownFormat.
    - 2a. Assign "text/plain" to wellKnownFormat.
  - 3. Else, if mimeType’s essence is "text/html", then On Windows, follow the convention described below: On MacOS, follow the convention described below: On Linux, ChromeOS, and Android, follow the convention described below:
    - 3a. Assign CF_HTML to wellKnownFormat.
    - 3a. Assign NSPasteboardTypeHTML to wellKnownFormat.
    - 3a. Assign "text/html" to wellKnownFormat.
  - 4. Else, if mimeType’s essence is "image/png", then On Windows, follow the convention described below: On MacOS, follow the convention described below: On Linux, ChromeOS, and Android, follow the convention described below:
    - 4a. Assign "PNG" to wellKnownFormat.
    - 4a. Assign NSPasteboardTypePNG to wellKnownFormat.
    - 4a. Assign "image/png" to wellKnownFormat.
  - 5. Else, if mimeType’s essence is "image/svg+xml", then On Windows, follow the convention described below: On MacOS, follow the convention described below: On Linux, ChromeOS, and Android, follow the convention described below:
    - 5a. Assign CFSTR_MIME_SVG_XML to wellKnownFormat.
    - 5a. Assign UTTypeSVG to wellKnownFormat.
    - 5a. Assign "image/svg+xml" to wellKnownFormat.
  - 6. Return wellKnownFormat.

### [well-known mime type from os specific format](https://w3c.github.io/clipboard-apis/#to-well-known-mime-type-from-os-specific-format)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat, for each convention.

- [x] [On Windows, follow the convention described below](https://w3c.github.io/clipboard-apis/#to-well-known-mime-type-from-os-specific-format) — On Windows, follow the convention described below:
  - 1. If osFormatName "UnicodeText", then set mimeTypeString to "text/plain".
  - 2. Else, if osFormatName "HTML Format", then set mimeTypeString to "text/html".
  - 3. Else, if osFormatName "PNG", then set mimeTypeString to "image/png".
  - 4. Else, if osFormatName CFSTR_MIME_SVG_XML, then set mimeTypeString to "image/svg+xml".

### [read web custom format](https://w3c.github.io/clipboard-apis/#to-read-web-custom-format)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::ReadWebCustomFormat.

- [x] [read web custom format](https://w3c.github.io/clipboard-apis/#read-web-custom-format) — Input: item, a clipboard item
  - 1. Let webCustomFormatMap be the os specific custom map name.
  - 2. Read webCustomFormatMap from the system clipboard.
  - 3. If webCustomFormatMap is empty, then return item.
  - 4. Let webCustomFormatMapString be the JSON string deserialized from webCustomFormatMap.
  - 5. For each (key, value) in webCustomFormatMapString:
    - 5a. Let mimeType be the result of parsing a MIME type given key.
    - 5b. If mimeType is failure, then continue the loop.
    - 5c. Let representation be a new representation.
    - 5d. Set representation’s MIME type to mimeType.
    - 5e. Set representation’s isCustom flag to true.
    - 5f. Set representation’s data to a new promise.
    - 5g. Append representation to item’s list of representations.

### [write web custom formats](https://w3c.github.io/clipboard-apis/#to-write-web-custom-formats)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::WriteWebCustomFormats.

- [x] [write web custom formats](https://w3c.github.io/clipboard-apis/#write-web-custom-formats) — Input: items, a sequence<Blob>
  - 1. Let idx be a number initialized to 0.
  - 2. Let webCustomFormatMap be the os specific custom map name.
  - 3. Let webCustomFormatMapString be an empty JSON string.
  - 4. For each item in items:
    - 4a. Let webCustomFormat be the os specific custom name.
    - 4b. Let webCustomFormatIdx be the result of appending idx to webCustomFormat.
    - 4c. Insert item’s type as key and webCustomFormatIdx as value into the webCustomFormatMapString using a JSON serializer.
    - 4d. Insert the item into the system clipboard using webCustomFormatIdx as the format.
    - 4e. Increment idx.
    - 4f. If idx is greater than 100, then break from this loop.
  - 5. Insert the webCustomFormatMapString into the system clipboard using webCustomFormatMap as the format.

### [os specific custom map name](https://w3c.github.io/clipboard-apis/#to-os-specific-custom-map-name)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::OsSpecificCustomMapName.

- [x] [On Windows, follow the convention described below](https://w3c.github.io/clipboard-apis/#to-os-specific-custom-map-name) — On Windows, follow the convention described below:
  - 1. Assign "Web Custom Format Map" to webCustomFormatMap.
  - 2. Return webCustomFormatMap.

### [os specific custom name](https://w3c.github.io/clipboard-apis/#to-os-specific-custom-name)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::OsSpecificCustomName.

- [x] [On Windows, follow the convention described below](https://w3c.github.io/clipboard-apis/#to-os-specific-custom-name) — On Windows, follow the convention described below:
  - 1. Assign "Web Custom Format" to webCustomFormat.
  - 2. Return webCustomFormat.

### [fire a clipboard event](https://w3c.github.io/clipboard-apis/#to-fire-a-clipboard-event)

Status: reviewed (2026-11-29)
> ClipboardAlgorithms::FireClipboardEvent; steps 11a-c in DataTransfer (DidClearData, DidSetData, CheckClipboardEntry).

- [x] [fire a clipboard event](https://w3c.github.io/clipboard-apis/#fire-a-clipboard-event) — Input: e, the ClipboardEvent to fire; Output: None
  - 1. Let clear-was-called be false
  - 2. Let types-to-clear be an empty list
  - 3. Let clipboard-event-data be a new DataTransfer object with an empty items list.
  - 4. Let clipboard-entry be the sequence number of the current clipboard content, or null if the OS clipboard does not support sequence numbers
  - 5. Let trusted be true if the event is generated by the user agent, false otherwise
  - 6. Let target be set as follows:
    - 6a. If the context is editable, then
      - 6a.i. Set target to be the element that contains the start of the visible selection or cursor in document order, or the body element if there is no visible selection or cursor.
    - 6b. Else, if the context is not editable, then
      - 6b.i. Set target to the focused node, or the body element if no node has focus.
  - 7. Process the event as follows:
    - 7a. If e is "paste", then
      - 7a.i. Set the clipboard-event-data’s internal drag data store mode flag to read-only.
      - 7a.ii. If trusted is true, or the implementation is configured to give script-generated events read access to the OS clipboard
        - 7a.ii.A. For each clipboard-part on the OS clipboard, carry out these steps:
          - 7a.ii.A.1. If clipboard-part contains plain text, then
            - 7a.ii.A.1a. Ensure the text is in the encoding the scripting engine uses internally
            - 7a.ii.A.1b. Let new-data be a new DataTransferItem with drag data item kind set to string and drag data item type string set to text/plain.
            - 7a.ii.A.1c. Set new-data’s data to the plain text.
            - 7a.ii.A.1d. Add new-data to clipboard-event-data’s items
          - 7a.ii.A.2. If clipboard-part represents file references, then for each file reference:
            - 7a.ii.A.2a. Determine MIME type of referenced file
            - 7a.ii.A.2b. Let new-data be a new DataTransferItem with drag data item kind set to file and drag data item type string set to the corresponding MIME type, or application/octet-stream if the file’s type is unknown.
            - 7a.ii.A.2c. Set new-data’s data to the file reference data.
            - 7a.ii.A.2d. Add new-data to clipboard-event-data’s items
          - 7a.ii.A.3. If clipboard-part contains HTML- or XHTML-formatted text, according to the operating system’s convention for describing such clipboard formats, then
            - 7a.ii.A.3a. If the implementation supports pasting HTML, then the implementation must process the markup by calling process an html paste event with clipboard-part and clipboard-event-data.
          - 7a.ii.A.4. If clipboard-part contains data in another supported binary or text-based format (see mandatory data types), then
            - 7a.ii.A.4a. Determine the MIME type of the data
            - 7a.ii.A.4b. Let new-data be a new DataTransferItem with drag data item kind set to file, drag data item type string set to the corresponding MIME type
            - 7a.ii.A.4c. Set new-data’s data to be the binary or text-based data.
            - 7a.ii.A.4d. Add new-data to clipboard-event-data’s items
      - 7a.iii. Update clipboard-event-data’s files property to match entries in clipboard-event-data’s items.
      - 7a.iv. Update clipboard-event-data’s types property to match entries in clipboard-event-data’s items.
    - 7b. If e is "copy" or "cut", then
      - 7b.i. Set the associated DataTransfer object’s internal drag data store mode flag to read/write
  - 8. Set e’s clipboardData to clipboard-event-data.
  - 9. Set e’s isTrusted to trusted.
  - 10. Set e’s composed to true.
  - 11. Dispatch the event e which bubbles and is cancelable, and which uses the ClipboardEvent interface, at target. Implementation requirements for access to data during event dispatch are defined in [HTML]. Some additional clipboard event-specific processing rules are given below: Warning! A malicious script listening to a paste event may set up a never-ending loop in order to read what the user place…
    - 11a. If a script calls clearData() or clear() and the DataTransfer object’s internal drag data store mode flag is read/write, then
      - 11a.i. Set the clear-was-called flag to true. If an argument is given, add the argument to the types-to-clear list.
    - 11b. If a script calls setData() or modifies items and the clear-was-called flag is true, then
      - 11b.i. If the types-to-clear list is empty, then
        - 11b.i.A. Set the clear-was-called flag to false, then
      - 11b.ii. Else, if setData()’s type argument or the new item’s drag data item type string is found in the types-to-clear list, then
        - 11b.ii.A. Remove it from the list. If the list is now empty, set the clear-was-called flag to false.
    - 11c. If a script calls getData() or accesses items in the DataTransferItemList and clipboard-entry is set, then
      - 11c.i. Check that the clipboard data’s sequence number matches clipboard-entry. If the clipboard no longer contains the same entry, set the DataTransferItemList object’s internal drag data store mode to protected.

### [process an HTML paste event](https://w3c.github.io/clipboard-apis/#to-process-html-paste-event)

Status: reviewed (2026-11-29)
> WebContentMarkupReader::ReadHTML (DIFFERENCES.md).

- [x] [process an HTML paste event](https://w3c.github.io/clipboard-apis/#process-an-html-paste-event) — Input: clipboard-part, the clipboard part to process; Input: clipboard-event-data, the DataTransfer object for this event; Output: None
  - 1. Let new-data be a new DataTransferItem with drag data item kind set to Plain Unicode string, drag data item type string set to text/html or application/xhtml+xml accordingly.
  - 2. Extract the markup from clipboard-part and use the relevant parser to construct a DOM tree.
  - 3. If the markup’s source URL is known, then resolve all relative URLs in HREF and SRC attributes using the source URL as base URL, and set the respective attributes to the resolved absolute URL.
  - 4. If the markup’s origin is from a local application, then check whether there are references to local files and/or other parts of the OS clipboard’s contents. If such references are found, references to sub-parts must be replaced by content-id references using the cid: URL scheme [RFC2392]. To do so, process each attribute referencing a local file or clipboard part according to the following steps:
    - 4a. If clipboard-event-data’s items already contains an entry for the referenced file or clipboard part, then
      - 4a.i. Set itemNumber to the index of the existing entry.
    - 4b. Else,
      - 4b.i. Let new-file-data be a new DataTransferItem with drag data item kind set to "file", and drag data item type string set to the MIME type of the file or clipboard part if known, or application/octet-stream if the file’s type is unknown.
      - 4b.ii. Let file-info be a new File object with name set to the name part of the HTML attribute contents, and lastModified set to the timestamp of the referenced file or 0 if the entry references a clipboard part.
      - 4b.iii. Set new-file-data’s internal File object to file-info.
      - 4b.iv. Add new-file-data to clipboard-event-data’s items and let itemNumber be the index of this entry in the DataTransferItemList.
    - 4c. Update the DOM attribute that referenced the local file or clipboard part to contain the string 'cid:' followed by itemNumber.
  - 5. Serialize the processed DOM and update new-data with the resulting HTML code.
  - 6. Add new-data to clipboard-event-data’s items.

## [Conformance](https://w3c.github.io/clipboard-apis/#w3c-conformance)

Status: n/a (back matter)

### [Document conventions](https://w3c.github.io/clipboard-apis/#w3c-conventions)

Status: n/a (back matter)

### [Conformant Algorithms](https://w3c.github.io/clipboard-apis/#w3c-conformant-algorithms)

Status: n/a (back matter)

## [Index](https://w3c.github.io/clipboard-apis/#index)

Status: n/a (back matter)

### [Terms defined by this specification](https://w3c.github.io/clipboard-apis/#index-defined-here)

Status: n/a (back matter)

### [Terms defined by reference](https://w3c.github.io/clipboard-apis/#index-defined-elsewhere)

Status: n/a (back matter)

## [References](https://w3c.github.io/clipboard-apis/#references)

Status: n/a (back matter)

### [Normative References](https://w3c.github.io/clipboard-apis/#normative)

Status: n/a (back matter)

### [Non-Normative References](https://w3c.github.io/clipboard-apis/#informative)

Status: n/a (back matter)

## [IDL Index](https://w3c.github.io/clipboard-apis/#idl-index)

Status: n/a (back matter)

## [Issues Index](https://w3c.github.io/clipboard-apis/#issues-index)

Status: n/a (back matter)
