# HTML review checklist: 4.8.4 Images

Generated from <https://html.spec.whatwg.org/> (https://html.spec.whatwg.org/commit-snapshots/30f7046075a1c19999caef3a52388f64d96acad7/) on 2026-11-28 by `Krystal.Web/tools/spec_checklist.py`: 19 algorithms. Regenerating keeps each section's status line and the `>` notes under it, and each algorithm's checkbox and the `>` notes under it. `python Krystal.Web/tools/spec_status.py html images` reports where each algorithm is implemented and tested.

Reviewing a section: find each algorithm's implementation (its `@see` link), label its steps as below (`// 1.`, `// 1a.`, `// 1a.i.` with the step's text), fix or record divergences (a step left out on purpose as `// 3. (Skipped: <reason>.)` with a `DIFFERENCES.md` entry, a bug as a `// FIXME:`, a `[!shouldfail]` test and a `KNOWN-ISSUES.md` entry), tag the tests that cover it (`[html:<anchor>]`), tick it, and set the section's status. A section without algorithms still has definitions and requirements to check against the code: note where they live in `>` lines under its status, and tag their tests with the definition's or the section's anchor.

Statuses: `unreviewed`, `in review`, `reviewed (<date>)`, `n/a (<reason>)`, and `outdated (<status>)` for a section whose algorithms changed in the specification since: regenerating unticks a changed algorithm with a `> changed since` note, and notes one that's gone with `> removed since`, for the section to be reviewed again. An algorithm is ticked once it's reviewed; one that doesn't apply is ticked with a `> n/a: <reason>` note. `python Krystal.Web/tools/spec_status.py html --tick <section anchor>` ticks a section's algorithms and sets its status.

#### [4.8.4 Images](https://html.spec.whatwg.org/multipage/images.html#images)

Status: reviewed (2026-11-01)
> Headings only.

##### [4.8.4.1 Introduction](https://html.spec.whatwg.org/multipage/images.html#introduction-3)

Status: n/a (introduction)
<!-- definitions: device-pixel-ratio viewport-based-selection art-direction image-format-based-selection -->

###### [4.8.4.1.1 Adaptive images](https://html.spec.whatwg.org/multipage/images.html#adaptive-images)

Status: n/a (examples)

##### [4.8.4.2 Attributes common to source, img, and link elements](https://html.spec.whatwg.org/multipage/images.html#attributes-common-to-source-and-img-elements)

Status: reviewed (2026-11-01)
> Headings only.

###### [4.8.4.2.1 Srcset attributes](https://html.spec.whatwg.org/multipage/images.html#srcset-attributes)

Status: reviewed (2026-11-01)
> `ParseImageCandidatesFromSrcsetAttribute` (`SrcsetParser.cpp`) reads image candidate strings; their validity is author conformance.
<!-- definitions: srcset-attribute width-descriptor width-descriptor-value pixel-density-descriptor pixel-density-descriptor-value -->

- [x] [image candidate string](https://html.spec.whatwg.org/multipage/images.html#image-candidate-string) — An image candidate string consists of the following components, in order, with the further restrictions described below this list:
  > `ParseImageCandidatesFromSrcsetAttribute`.
  - 1. Zero or more ASCII whitespace.
  - 2. A valid non-empty URL that does not start or end with a U+002C COMMA character (,), referencing a non-interactive, optionally animated, image resource that is neither paged nor scripted.
  - 3. Zero or more ASCII whitespace.
  - 4. Zero or one of the following: A width descriptor, consisting of: ASCII whitespace, a valid non-negative integer giving a number greater than zero representing the width descriptor value, and a U+0077 LATIN SMALL LETTER W character.; A pixel density descriptor, consisting of: ASCII whitespace, a valid floating-point number giving a number greater than zero representing the pixel density descriptor…
  - 5. Zero or more ASCII whitespace.

###### [4.8.4.2.2 Sizes attributes](https://html.spec.whatwg.org/multipage/images.html#sizes-attributes)

Status: reviewed (2026-11-01)
> `css::SizesAttributeParser`; a valid source size list's grammar is what it parses.
<!-- definitions: sizes-attribute valdef-sizes-auto -->

- [x] [valid source size list](https://html.spec.whatwg.org/multipage/images.html#valid-source-size-list) — A valid source size list is a string that matches the following grammar: [CSSVALUES] [MQ]
  > `css::SizesAttributeParser`.

##### [4.8.4.3 Processing model](https://html.spec.whatwg.org/multipage/images.html#images-processing-model)

Status: reviewed (2026-11-01)
> `HTMLImageElement` with `ImageLoader`: `UsesSrcsetOrPicture`, `Complete` (available and fully decodable), and the density-corrected size from the image decoder.
<!-- definitions: current-request pending-request image-request img-req-state img-req-url img-req-data img-none img-inc img-all img-error last-selected-source last-auto-sizes-width current-pixel-density preferred-density-corrected-dimensions source-set image-source source-size-2 concept-microsyntax-parse-error -->

- [x] [available](https://html.spec.whatwg.org/multipage/images.html#img-available) — When an image request's state is either partially available or completely available, the image request is said to be available.
  > `ImageLoader::Image()` with its image loaded.

- [x] [fully decodable](https://html.spec.whatwg.org/multipage/images.html#img-good) — When an img element's current request's state is completely available and the user agent can decode the media data without errors, then the img element is said to be fully decodable.
  > `HTMLImageElement::Complete` without an error.

- [x] [use srcset or picture](https://html.spec.whatwg.org/multipage/images.html#use-srcset-or-picture) — An img element is said to use srcset or picture if it has a srcset attribute specified or if it has a parent that is a picture element.
  > `HTMLImageElement::UsesSrcsetOrPicture`.

- [x] [density-corrected natural width and height](https://html.spec.whatwg.org/multipage/images.html#density-corrected-intrinsic-width-and-height) — To determine the density-corrected natural width and height of an img element img:
  > `NaturalWidth` and `NaturalHeight`: the image's size for the selected density (`EffectiveImageDevicePixelRatio`).
  - 1. Let density be img's current request's current pixel density.
  - 2. Let dimensions be img's current request's preferred density-corrected dimensions.
  - 3. If dimensions is not null, then set dimensions's width to dimensions's width divided by density, set dimensions's height to dimensions's height divided by density, and return dimensions.
  - 4. Let intrinsicWidth, intrinsicHeight, and intrinsicRatio be img's intrinsic width, intrinsic height, and intrinsic aspect ratio, if any, respectively.
  - 5. If intrinsicWidth is not absent, then set intrinsicWidth to intrinsicWidth divided by density.
  - 6. If intrinsicHeight is not absent, then set intrinsicHeight to intrinsicHeight divided by density.
  - 7. Return the result of applying the default sizing algorithm with intrinsicWidth, intrinsicHeight, and intrinsicRatio, using a default object size of 300 by 150.

###### [4.8.4.3.1 When to obtain images](https://html.spec.whatwg.org/multipage/images.html#when-to-obtain-images)

Status: reviewed (2026-11-01)
> Images are obtained immediately, or when visible for lazy images (`LazyLoadImageObserver`).

###### [4.8.4.3.2 Reacting to DOM mutations](https://html.spec.whatwg.org/multipage/images.html#reacting-to-dom-mutations)

Status: reviewed (2026-11-01)
> `HTMLImageElement::SelectImageSource(RelevantMutation::Yes)` on `src`, `srcset`, `sizes`, `crossorigin` and `referrerpolicy` changes, picture insertions, removals and moves (4.8.2, 4.8.3), and adoption.

- [x] [relevant mutations](https://html.spec.whatwg.org/multipage/images.html#relevant-mutations) — The relevant mutations for an img element are as follows:
  > `SelectImageSource(RelevantMutation::Yes)`.

###### [4.8.4.3.3 The list of available images](https://html.spec.whatwg.org/multipage/images.html#the-list-of-available-images)

Status: reviewed (2026-11-01)
> The memory cache stands in for it (see `DIFFERENCES.md`).
<!-- definitions: list-of-available-images ignore-higher-layer-caching -->

###### [4.8.4.3.4 Decoding images](https://html.spec.whatwg.org/multipage/images.html#decoding-images)

Status: reviewed (2026-11-01)
> Images are decoded when painted; the `decoding` hint isn't used (FIXME in `RenderImage.cpp`).
<!-- definitions: img-decoding-process image-decoding-hint -->

###### [4.8.4.3.5 Updating the image data](https://html.spec.whatwg.org/multipage/images.html#updating-the-image-data)

Status: outdated (reviewed 2026-11-01)
> `HTMLImageElement::SelectImageSource` and `ImageLoader::UpdateFromElement`, which follow upstream rather than these steps (see `DIFFERENCES.md`).
> Fixed: an image that uses srcset or picture without a selected source didn't fire error (step 11b.ii).

- [ ] [update the image data](https://html.spec.whatwg.org/multipage/images.html#update-the-image-data) — When the user agent is to update the image data of an img element element, optionally with the restart animation flag set, optionally with the maybe omit events flag set, it must run the following steps:
  > changed since the 2026-10-31 checklist: review it again.
  - 1. If element's node document is not fully active:
    - 1a. Continue running this algorithm in parallel.
    - 1b. Wait until element's node document is fully active.
    - 1c. If another instance of this algorithm for element was started after this instance (even if it aborted and is no longer running), then return.
    - 1d. Queue a microtask to continue this algorithm.
  - 2. Update the source set for element.
  - 3. If the user agent cannot support images, or its support for images has been disabled, then abort the image request for the current request and the pending request, set the current request's state to unavailable, set the pending request to null, and return.
  - 4. Let previousURL be the current request's current URL.
  - 5. Let selected source be null and selected pixel density be undefined.
  - 6. If element does not use srcset or picture and it has a src attribute specified whose value is not the empty string, then set selected source to the value of element's src attribute and set selected pixel density to 1.0.
  - 7. Set element's last selected source to selected source.
  - 8. If selected source is not null:
    - 8a. Let urlString be the result of encoding-parsing-and-serializing a URL given selected source, relative to element's node document.
    - 8b. If urlString is failure, then abort this inner set of steps.
    - 8c. Let key be a tuple consisting of urlString, element's crossorigin attribute's mode, and, if that mode is not No CORS, element's node document's origin.
    - 8d. If the list of available images contains an entry for key:
      - 8d.i. Set the ignore higher-layer caching flag for that entry.
      - 8d.ii. Abort the image request for the current request and the pending request.
      - 8d.iii. Set the pending request to null.
      - 8d.iv. Set the current request to a new image request whose image data is that of the entry and whose state is completely available.
      - 8d.v. Prepare the current request for presentation given element.
      - 8d.vi. Set the current request's current pixel density to selected pixel density.
      - 8d.vii. Queue an element task on the DOM manipulation task source given element and the following steps:
        - 8d.vii.A. If restart animation is set, then restart the animation.
        - 8d.vii.B. Set the current request's current URL to urlString.
        - 8d.vii.C. If maybe omit events is not set or previousURL is not equal to urlString, then fire an event named load at element.
      - 8d.viii. Abort the update the image data algorithm.
  - 9. Queue a microtask to perform the rest of this algorithm, allowing the task that invoked this algorithm to continue.
  - 10. If another instance of this algorithm for element was started after this instance (even if it aborted and is no longer running), then return.
  - 11. Let selected be the result of selecting an image source given element.
  - 12. If selected is null:
    - 12a. Set the current request's state to broken, abort the image request for the current request and the pending request, and set the pending request to null.
    - 12b. Queue an element task on the DOM manipulation task source given element and the following steps:
      - 12b.i. Change the current request's current URL to the empty string.
      - 12b.ii. If all of the following are true: element has a src attribute or it uses srcset or picture; and; maybe omit events is not set or previousURL is not the empty string, then fire an event named error at element.
    - 12c. Return.
  - 13. Set selected source to selected[0] and selected pixel density to selected[1].
  - 14. Let urlString be the result of encoding-parsing-and-serializing a URL given selected source, relative to element's node document.
  - 15. If urlString is failure:
    - 15a. Abort the image request for the current request and the pending request.
    - 15b. Set the current request's state to broken.
    - 15c. Set the pending request to null.
    - 15d. Queue an element task on the DOM manipulation task source given element and the following steps:
      - 15d.i. Change the current request's current URL to selected source.
      - 15d.ii. If maybe omit events is not set or previousURL is not equal to selected source, then fire an event named error at element.
    - 15e. Return.
  - 16. If the pending request is not null and urlString is the same as the pending request's current URL, then return.
  - 17. If urlString is the same as the current request's current URL and the current request's state is partially available:
    - 17a. Abort the image request for the pending request.
    - 17b. If restart animation is set, then queue an element task on the DOM manipulation task source given element to restart the animation.
    - 17c. Return.
  - 18. Abort the image request for the pending request.
  - 19. Set image request to a new image request whose current URL is urlString.
  - 20. If the current request's state is unavailable or broken, then set the current request to image request. Otherwise, set the pending request to image request.
  - 21. Let request be the result of creating a potential-CORS request given urlString, "image", and the current state of element's crossorigin content attribute.
  - 22. Set request's client to element's node document's relevant settings object.
  - 23. Set request's initiator type to "img".
  - 24. If element uses srcset or picture, set request's initiator to "imageset".
  - 25. Set request's referrer policy to the current state of element's referrerpolicy attribute.
  - 26. Set request's priority to the current state of element's fetchpriority attribute.
  - 27. Let delay load event be true if the img's lazy loading attribute is in the Eager state, or if scripting is disabled for the img, and false otherwise.
  - 28. If the will lazy load element steps given the img return true:
    - 28a. Set the img's lazy load resumption steps to the rest of this algorithm starting with the step labeled fetch the image.
    - 28b. Start intersection-observing a lazy loading element for element.
    - 28c. Return.
  - 29. Fetch the image: Fetch request. Return from this algorithm, and run the remaining steps as part of the fetch's processResponse for the response response. The resource obtained in this fashion, if any, is image request's image data. It can be either CORS-same-origin or CORS-cross-origin; this affects the image's interaction with other APIs (e.g., when used on a canvas). When delay load event is tr…
  - 30. As soon as possible, jump to the first applicable entry from the following list: If the resource type is multipart/x-mixed-replace The next task that is queued by the networking task source while the image is being fetched must run the following steps: Each task that is queued by the networking task source while the image is being fetched must update the presentation of the image, but as each new…
    - 30a. If image request is the pending request and at least one body part has been completely decoded, abort the image request for the current request, and upgrade the pending request to the current request.
    - 30b. Otherwise, if image request is the pending request and the user agent is able to determine that image request's image is corrupted in some fatal way such that the image dimensions cannot be obtained, abort the image request for the current request, upgrade the pending request to the current request, and set the current request's state to broken.
    - 30c. Otherwise, if image request is the current request, its state is unavailable, and the user agent is able to determine image request's image's width and height, set the current request's state to partially available.
    - 30d. Otherwise, if image request is the current request, its state is unavailable, and the user agent is able to determine that image request's image is corrupted in some fatal way such that the image dimensions cannot be obtained, set the current request's state to broken.
    - 30a. Set element's current request's state to completely available.
    - 30b. If maybe omit events is not set or previousURL is not equal to urlString, then queue an element task on the DOM manipulation task source given element to fire an event named load at element.
    - 30a. If the user agent is able to determine image request's image's width and height, and image request is the pending request, set image request's state to partially available.
    - 30b. Otherwise, if the user agent is able to determine image request's image's width and height, and image request is the current request, prepare image request for presentation given element and set image request's state to partially available.
    - 30c. Otherwise, if the user agent is able to determine that image request's image is corrupted in some fatal way such that the image dimensions cannot be obtained, and image request is the pending request:
      - 30c.i. Abort the image request for the current request and the pending request.
      - 30c.ii. Upgrade the pending request to the current request.
      - 30c.iii. Set the current request's state to broken.
      - 30c.iv. Fire an event named error at element.
    - 30d. Otherwise, if the user agent is able to determine that image request's image is corrupted in some fatal way such that the image dimensions cannot be obtained, and image request is the current request:
      - 30d.i. Abort the image request for image request.
      - 30d.ii. If maybe omit events is not set or previousURL is not equal to urlString, then fire an event named error at element.
    - 30a. If image request is the pending request, abort the image request for the current request, upgrade the pending request to the current request, and prepare image request for presentation given element.
    - 30b. Set image request to the completely available state.
    - 30c. Add the image to the list of available images using the key key, with the ignore higher-layer caching flag set.
    - 30d. If maybe omit events is not set or previousURL is not equal to urlString, then fire an event named load at element.

- [x] [abort the image request](https://html.spec.whatwg.org/multipage/images.html#abort-the-image-request) — To abort the image request for an image request or null image request means to run the following steps:
  > Replacing the `CachedImage` in `ImageLoader::DidUpdateCachedImage`.
  - 1. If image request is null, then return.
  - 2. Forget image request's image data, if any.
  - 3. Abort any instance of the fetching algorithm for image request, discarding any pending tasks generated by that algorithm.

- [x] [upgrade the pending request to the current request](https://html.spec.whatwg.org/multipage/images.html#upgrade-the-pending-request-to-the-current-request) — To upgrade the pending request to the current request for an img element means to run the following steps:
  > n/a: there's no pending request (see `DIFFERENCES.md`).
  - 1. Set the img element's current request to the pending request.
  - 2. Set the img element's pending request to null.

###### [4.8.4.3.6 Preparing an image for presentation](https://html.spec.whatwg.org/multipage/images.html#preparing-an-image-for-presentation)

Status: reviewed (2026-11-01)
> The image decoder's density-corrected size (`ImageDecoder::FrameDensityCorrectedSizeAtIndex`), from a JPEG's EXIF resolution (`EXIFMetadata::Read`); PNG and WebP EXIF are ignored, as in Chrome. There are no cross-origin images.

- [x] [prepare an image for presentation](https://html.spec.whatwg.org/multipage/images.html#prepare-an-image-for-presentation) — To prepare an image for presentation for an image request req given image element img:
  - 1. Let exifTagMap be the EXIF tags obtained from req's image data, as defined by the relevant codec. [EXIF]
  - 2. Let physicalWidth and physicalHeight be the width and height obtained from req's image data, as defined by the relevant codec.
  - 3. Let dimX be the value of exifTagMap's tag 0xA002 (PixelXDimension).
  - 4. Let dimY be the value of exifTagMap's tag 0xA003 (PixelYDimension).
  - 5. Let resX be the value of exifTagMap's tag 0x011A (XResolution).
  - 6. Let resY be the value of exifTagMap's tag 0x011B (YResolution).
  - 7. Let resUnit be the value of exifTagMap's tag 0x0128 (ResolutionUnit).
  - 8. If all the following are true: dimX is a positive integer;; dimY is a positive integer;; resX is a positive floating-point number;; resY is a positive floating-point number;; physicalWidth × 72 / resX is dimX;; physicalHeight × 72 / resY is dimY;; resUnit is 2 (Inch), then:
    - 8a. If req's image data is CORS-cross-origin, then set img's natural dimensions to dimX and dimY, and scale img's pixel data accordingly.
    - 8b. Otherwise, set req's preferred density-corrected dimensions to a struct with its width set to dimX and its height set to dimY.
  - 9. Update req's img element's presentation appropriately.

###### [4.8.4.3.7 Selecting an image source](https://html.spec.whatwg.org/multipage/images.html#selecting-an-image-source)

Status: outdated (reviewed 2026-11-01)
> `HTMLImageElement::SelectImageSource`, and `PickBestImageCandidate` in `SrcsetParser.cpp`: the lowest density at least the device scale factor, else the highest.

- [ ] [select an image source](https://html.spec.whatwg.org/multipage/images.html#select-an-image-source) — To select an image source given an img element el, perform the following steps. They return a tuple consisting of a string (the URL) and a number (the pixel density), or null.
  > changed since the 2026-10-31 checklist: review it again.
  - 1. Update the source set for el.
  - 2. Return the result of selecting an image source from a source set given el's source set and el's node document.

- [ ] [select an image source from a source set](https://html.spec.whatwg.org/multipage/images.html#select-an-image-source-from-a-source-set) — To select an image source from a source set given a source set sourceSet and a Document document, perform the following steps. They return a tuple consisting of a string (the URL) and a number (the pixel density), or null.
  > changed since the 2026-10-31 checklist: review it again.
  - 1. If sourceSet is empty, then return null.
  - 2. Let candidates be a new list.
  - 3. For each image source entry of sourceSet:
    - 3a. If candidates does not contain an image source whose associated pixel density is equal to entry's associated pixel density, then append entry to candidates.
  - 4. Set candidates to the result of sorting candidates in ascending order, with a being less than b if a's associated pixel density is less than b's associated pixel density.
  - 5. Let devicePixelRatio be 1.0.
  - 6. If document is fully active, then set devicePixelRatio to the result of determining the device pixel ratio for document. [CSSOMVIEW]
  - 7. Let selectedSource be the first image source in candidates whose associated pixel density is greater than or equal to devicePixelRatio, if there is one; otherwise the last image source in candidates.
  - 8. If candidates contains an image source whose associated pixel density is greater than selectedSource's associated pixel density and whose image data is already available without a network request (for example, in document's list of available images, in an in-memory cache, or via a data: URL), then the user agent may set selectedSource to one such image source.
  - 9. Return (selectedSource's URL, selectedSource's associated pixel density).

###### [4.8.4.3.8 Creating a source set from attributes](https://html.spec.whatwg.org/multipage/images.html#creating-a-source-set-from-attributes)

Status: outdated (reviewed 2026-11-01)
> `BestFitSourceForImageAttributes`: the default source is always added, but loses to an earlier 1x entry and is ignored with widths.

- [ ] [create a source set](https://html.spec.whatwg.org/multipage/images.html#create-a-source-set) — When asked to create a source set given a string default source, a string srcset, a string or null sizes, and an img element or null img:
  > changed since the 2026-10-31 checklist: review it again.
  - 1. Let source set be an empty source set.
  - 2. If srcset is not an empty string, then set source set to the result of parsing srcset.
  - 3. Set source set's source size to the result of parsing sizes with img.
  - 4. If default source is not the empty string and source set does not contain an image source with a pixel density descriptor value of 1, and no image source with a width descriptor, append default source to source set.
  - 5. Normalize the source densities of source set.
  - 6. Return source set.

###### [4.8.4.3.9 Updating the source set](https://html.spec.whatwg.org/multipage/images.html#updating-the-source-set)

Status: outdated (reviewed 2026-11-01)
> `HTMLImageElement::BestFitSourceFromPictureElement` and `SelectImageSource`. `<link imagesrcset>` is for preloads, which aren't supported (see `KNOWN-ISSUES.md`).

- [ ] [update the source set](https://html.spec.whatwg.org/multipage/images.html#update-the-source-set) — When asked to update the source set for a given img or link element el, user agents must do the following:
  > changed since the 2026-10-31 checklist: review it again.
  - 1. Set el's source set to an empty source set.
  - 2. Let elements be « el ».
  - 3. Let img be el if el is an img element, otherwise null.
  - 4. If img is not null:
    - 4a. Set img's dimension attribute source to img.
    - 4b. If img's parent node is a picture element, then replace the contents of elements with img's parent node's child elements, retaining relative order.
  - 5. For each child of elements:
    - 5a. If child is el:
      - 5a.i. Let default source be the empty string.
      - 5a.ii. Let srcset be the empty string.
      - 5a.iii. Let sizes be null.
      - 5a.iv. If el is an img element that has a srcset attribute, then set srcset to that attribute's value.
      - 5a.v. Otherwise, if el is a link element that has an imagesrcset attribute, then set srcset to that attribute's value.
      - 5a.vi. If el is an img element that has a sizes attribute, then set sizes to that attribute's value.
      - 5a.vii. Otherwise, if el is a link element that has an imagesizes attribute, then set sizes to that attribute's value.
      - 5a.viii. If el is an img element that has a src attribute, then set default source to that attribute's value.
      - 5a.ix. Otherwise, if el is a link element that has an href attribute, then set default source to that attribute's value.
      - 5a.x. Set el's source set to the result of creating a source set given default source, srcset, sizes, and img.
      - 5a.xi. Return.
    - 5b. If child is not a source element, then continue.
    - 5c. If child does not have a srcset attribute, continue to the next child.
    - 5d. Parse child's srcset attribute and let source set be the returned source set.
    - 5e. If source set has zero image sources, continue to the next child.
    - 5f. If child has a media attribute, and its value does not match the environment, continue to the next child.
    - 5g. Let childSizes be null.
    - 5h. If child has a sizes attribute, then set childSizes to that attribute's value.
    - 5i. Otherwise, if img has a sizes attribute, then set childSizes to that attribute's value.
    - 5j. Set source set's source size to the result of parsing childSizes with img.
    - 5k. If child has a type attribute, and its value is an unknown or unsupported MIME type, continue to the next child.
    - 5l. If child has width or height attributes, set el's dimension attribute source to child.
    - 5m. Normalize the source densities of source set.
    - 5n. Set el's source set to source set.
    - 5o. Return.

###### [4.8.4.3.10 Parsing a srcset attribute](https://html.spec.whatwg.org/multipage/images.html#parsing-a-srcset-attribute)

Status: reviewed (2026-11-01)
> `ParseImageCandidatesFromSrcsetAttribute`, with `TokenizeDescriptors` and `ParseDescriptors`.

- [x] [parse a srcset attribute](https://html.spec.whatwg.org/multipage/images.html#parse-a-srcset-attribute) — When asked to parse a srcset attribute from an element, parse the value of the element's srcset attribute as follows:
  - 1. Let input be the value passed to this algorithm.
  - 2. Let position be a pointer into input, initially pointing at the start of the string.
  - 3. Let candidates be an initially empty source set.
  - 4. Splitting loop: Collect a sequence of code points that are ASCII whitespace or U+002C COMMA characters from input given position. If any U+002C COMMA characters were collected, that is a parse error.
  - 5. If position is past the end of input, return candidates.
  - 6. Collect a sequence of code points that are not ASCII whitespace from input given position, and let url be the result.
  - 7. Let descriptors be a new empty list.
  - 8. If url ends with U+002C (,): Otherwise:
    - 8a. Remove all trailing U+002C COMMA characters from url. If this removed more than one character, that is a parse error.
    - 8a. Descriptor tokenizer: Skip ASCII whitespace within input given position.
    - 8b. Let current descriptor be the empty string.
    - 8c. Let state be in descriptor.
    - 8d. Let c be the character at position. Do the following depending on the value of state. For the purpose of this step, "EOF" is a special character representing that position is past the end of input. In descriptor Do the following, depending on the value of c: ASCII whitespaceIf current descriptor is not empty, append current descriptor to descriptors and let current descriptor be the empty string.…
  - 9. Descriptor parser: Let error be no.
  - 10. Let width be absent.
  - 11. Let density be absent.
  - 12. Let future-compat-h be absent.
  - 13. For each descriptor in descriptors, run the appropriate set of steps from the following list: If the descriptor consists of a valid non-negative integer followed by a U+0077 LATIN SMALL LETTER W character If the descriptor consists of a valid floating-point number followed by a U+0078 LATIN SMALL LETTER X character If the descriptor consists of a valid non-negative integer followed by a U+0068 LA…
    - 13a. If the user agent does not support the sizes attribute, let error be yes.
    - 13b. If width and density are not both absent, then let error be yes.
    - 13c. Apply the rules for parsing non-negative integers to the descriptor. If the result is 0, let error be yes. Otherwise, let width be the result.
    - 13a. If width, density and future-compat-h are not all absent, then let error be yes.
    - 13b. Apply the rules for parsing floating-point number values to the descriptor. If the result is less than 0, let error be yes. Otherwise, let density be the result.
    - 13a. If future-compat-h and density are not both absent, then let error be yes.
    - 13b. Apply the rules for parsing non-negative integers to the descriptor. If the result is 0, let error be yes. Otherwise, let future-compat-h be the result.
  - 14. If future-compat-h is not absent and width is absent, let error be yes.
  - 15. If error is still no, then append a new image source to candidates whose URL is url, associated with a width width if not absent and a pixel density density if not absent. Otherwise, there is a parse error.
  - 16. Return to the step labeled splitting loop.

###### [4.8.4.3.11 Parsing a sizes attribute](https://html.spec.whatwg.org/multipage/images.html#parsing-a-sizes-attribute)

Status: outdated (reviewed 2026-11-01)
> `css::SizesAttributeParser::Parse`; `100vw` is truncated to whole pixels (see `DIFFERENCES.md`), and there's no `auto` (see `KNOWN-ISSUES.md`).

- [ ] [parse a sizes attribute](https://html.spec.whatwg.org/multipage/images.html#parse-a-sizes-attribute) — When asked to parse a sizes attribute from a string or null sizes, with an img element or null img:
  > changed since the 2026-10-31 checklist: review it again.
  - 1. If sizes is null, then return 100vw.
  - 2. Let unparsed sizes list be the result of parsing a comma-separated list of component values from sizes. [CSSSYNTAX]
  - 3. If unparsed sizes list is empty, then that is a parse error; return 100vw.
  - 4. Let size be null.
  - 5. For each unparsed size of unparsed sizes list:
    - 5a. Remove all consecutive <whitespace-token>s from the start and end of unparsed size. If unparsed size is now empty, then that is a parse error; continue.
    - 5b. If unparsed size consists of a single <ident-token> whose value is an ASCII case-insensitive match for "auto":
      - 5b.i. If img is null or img does not allow auto-sizes, then that is a parse error; continue.
      - 5b.ii. If this was not the first item in unparsed sizes list, then that is a parse error.
      - 5b.iii. If img is not being rendered and img's last auto-sizes width is null, then continue.
      - 5b.iv. If img is not being rendered, then return img's last auto-sizes width.
      - 5b.v. Set size to the concrete object size width of img, in CSS pixels.
      - 5b.vi. Set img's last auto-sizes width to size.
      - 5b.vii. Return size.
    - 5c. If the last component value in unparsed size is a valid non-negative <source-size-value>, then set size to its value and remove the component value from unparsed size. Any CSS function other than the math functions is invalid. Otherwise, there is a parse error; continue.
    - 5d. Remove all consecutive <whitespace-token>s from the end of unparsed size. If unparsed size is now empty:
      - 5d.i. If this was not the last item in unparsed sizes list, then that is a parse error.
      - 5d.ii. Return size.
    - 5e. Parse the remaining component values in unparsed size as a <media-condition>. If it does not parse correctly, or it does parse correctly but the <media-condition> evaluates to false, then continue. [MQ]
    - 5f. Return size.
  - 6. Return 100vw.

###### [4.8.4.3.12 Normalizing the source densities](https://html.spec.whatwg.org/multipage/images.html#normalizing-the-source-densities)

Status: reviewed (2026-11-01)
> `PickBestImageCandidate` in `SrcsetParser.cpp`.

- [x] [normalize the source densities](https://html.spec.whatwg.org/multipage/images.html#normalise-the-source-densities) — When asked to normalize the source densities of a source set source set, the user agent must do the following:
  - 1. Let source size be source set's source size.
  - 2. For each image source in source set:
    - 2a. If the image source has a pixel density descriptor, continue to the next image source.
    - 2b. Otherwise, if the image source has a width descriptor, replace the width descriptor with a pixel density descriptor with a value of the width descriptor value divided by source size and a unit of x.
    - 2c. Otherwise, give the image source a pixel density descriptor of 1x.

###### [4.8.4.3.13 Reacting to environment changes](https://html.spec.whatwg.org/multipage/images.html#reacting-to-environment-changes)

Status: n/a (not implemented: images don't select a source again when the environment changes; see `KNOWN-ISSUES.md`)

- [ ] [react to changes in the environment](https://html.spec.whatwg.org/multipage/images.html#img-environment-changes) — The user agent may at any time run the following algorithm to update an img element's image in order to react to changes in the environment. (User agents are not required to ever run this algorithm; for example, if the user is not looking at the page any more, the user agent might want to wait unti…
  > n/a: not implemented (see `KNOWN-ISSUES.md`).
  > changed since the 2026-10-31 checklist: review it again.
  - 1. Await a stable state. The synchronous section consists of all the remaining steps of this algorithm until the algorithm says the synchronous section has ended. (Steps in synchronous sections are marked with ⌛.)
  - 2. ⌛ If the img element does not use srcset or picture, its node document is not fully active, it has image data whose resource type is multipart/x-mixed-replace, or its pending request is not null, then return.
  - 3. ⌛ Let selected be the result of selecting an image source given the img element.
  - 4. ⌛ If selected is null, then return.
  - 5. ⌛ Let selected source be selected[0] and selected pixel density be selected[1].
  - 6. ⌛ If selected source and selected pixel density are the same as the element's last selected source and current pixel density, then return.
  - 7. ⌛ Let urlString be the result of encoding-parsing-and-serializing a URL given selected source, relative to the element's node document.
  - 8. ⌛ If urlString is failure, then return.
  - 9. ⌛ Let corsAttributeState be the state of the element's crossorigin content attribute.
  - 10. ⌛ Let origin be the img element's node document's origin.
  - 11. ⌛ Let client be the img element's node document's relevant settings object.
  - 12. ⌛ Let key be a tuple consisting of urlString, corsAttributeState, and, if corsAttributeState is not No CORS, origin.
  - 13. ⌛ Let image request be a new image request whose current URL is urlString.
  - 14. ⌛ Set the element's pending request to image request.
  - 15. End the synchronous section, continuing the remaining steps in parallel.
  - 16. Let finishUpdate be the following steps:
    - 16a. If the img element has experienced relevant mutations since this algorithm started, then set the pending request to null and abort these steps.
    - 16b. Set the img element's last selected source to selected source and the img element's current pixel density to selected pixel density.
    - 16c. Set the image request's state to completely available.
    - 16d. Add the image to the list of available images using the key key, with the ignore higher-layer caching flag set.
    - 16e. Upgrade the pending request to the current request.
    - 16f. Prepare image request for presentation given the img element.
    - 16g. Fire an event named load at the img element.
  - 17. If the list of available images contains an entry for key:
    - 17a. Set image request's image data to that of the entry.
    - 17b. Queue an element task on the DOM manipulation task source given the img element and finishUpdate.
  - 18. Otherwise:
    - 18a. Let request be the result of creating a potential-CORS request given urlString, "image", and corsAttributeState.
    - 18b. Set request's client to client and set request's initiator to "imageset".
    - 18c. Set request's initiator type to "img".
    - 18d. Set request's referrer policy to the current state of the element's referrerpolicy attribute.
    - 18e. Set request's priority to the current state of the element's fetchpriority attribute.
    - 18f. Fetch request, with processResponse set to the following steps given response response:
      - 18f.i. If response's unsafe response is a network error or if the image format is unsupported (as determined by applying the image sniffing rules, again as mentioned earlier), or if the user agent is able to determine that image request's image is corrupted in some fatal way such that the image dimensions cannot be obtained, or if the resource type is multipart/x-mixed-replace, then set the pending requ…
      - 18f.ii. Otherwise, response's unsafe response is image request's image data. It can be either CORS-same-origin or CORS-cross-origin; this affects the image's interaction with other APIs (e.g., when used on a canvas).
      - 18f.iii. Queue an element task on the DOM manipulation task source given the img element and finishUpdate.

##### [4.8.4.4 Requirements for providing text to act as an alternative for images](https://html.spec.whatwg.org/multipage/images.html#alt)

Status: n/a (author conformance)

###### [4.8.4.4.1 General guidelines](https://html.spec.whatwg.org/multipage/images.html#general-guidelines)

Status: n/a (author conformance)

###### [4.8.4.4.2 A link or button containing nothing but the image](https://html.spec.whatwg.org/multipage/images.html#a-link-or-button-containing-nothing-but-the-image)

Status: n/a (author conformance)

###### [4.8.4.4.3 A phrase or paragraph with an alternative graphical representation: charts, diagrams, graphs, maps, illustrations](https://html.spec.whatwg.org/multipage/images.html#a-phrase-or-paragraph-with-an-alternative-graphical-representation:-charts,-diagrams,-graphs,-maps,-illustrations)

Status: n/a (author conformance)

###### [4.8.4.4.4 A short phrase or label with an alternative graphical representation: icons, logos](https://html.spec.whatwg.org/multipage/images.html#a-short-phrase-or-label-with-an-alternative-graphical-representation:-icons,-logos)

Status: n/a (author conformance)

###### [4.8.4.4.5 Text that has been rendered to a graphic for typographical effect](https://html.spec.whatwg.org/multipage/images.html#text-that-has-been-rendered-to-a-graphic-for-typographical-effect)

Status: n/a (author conformance)

###### [4.8.4.4.6 A graphical representation of some of the surrounding text](https://html.spec.whatwg.org/multipage/images.html#a-graphical-representation-of-some-of-the-surrounding-text)

Status: n/a (author conformance)

###### [4.8.4.4.7 Ancillary images](https://html.spec.whatwg.org/multipage/images.html#ancillary-images)

Status: n/a (author conformance)

###### [4.8.4.4.8 A purely decorative image that doesn't add any information](https://html.spec.whatwg.org/multipage/images.html#a-purely-decorative-image-that-doesn't-add-any-information)

Status: n/a (author conformance)

###### [4.8.4.4.9 A group of images that form a single larger picture with no links](https://html.spec.whatwg.org/multipage/images.html#a-group-of-images-that-form-a-single-larger-picture-with-no-links)

Status: n/a (author conformance)

###### [4.8.4.4.10 A group of images that form a single larger picture with links](https://html.spec.whatwg.org/multipage/images.html#a-group-of-images-that-form-a-single-larger-picture-with-links)

Status: n/a (author conformance)

###### [4.8.4.4.11 A key part of the content](https://html.spec.whatwg.org/multipage/images.html#a-key-part-of-the-content)

Status: n/a (author conformance)

###### [4.8.4.4.12 An image not intended for the user](https://html.spec.whatwg.org/multipage/images.html#an-image-not-intended-for-the-user)

Status: n/a (author conformance)

###### [4.8.4.4.13 An image in an email or private document intended for a specific person who is known to be able to view images](https://html.spec.whatwg.org/multipage/images.html#an-image-in-an-e-mail-or-private-document-intended-for-a-specific-person-who-is-known-to-be-able-to-view-images)

Status: n/a (author conformance)

###### [4.8.4.4.14 Guidance for markup generators](https://html.spec.whatwg.org/multipage/images.html#guidance-for-markup-generators)

Status: n/a (author conformance)
<!-- definitions: attr-img-generator-unable-to-provide-required-alt -->

###### [4.8.4.4.15 Guidance for conformance checkers](https://html.spec.whatwg.org/multipage/images.html#guidance-for-conformance-checkers)

Status: n/a (author conformance)
