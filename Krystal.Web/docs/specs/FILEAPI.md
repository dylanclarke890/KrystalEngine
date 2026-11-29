# File API review checklist

Generated from <https://w3c.github.io/FileAPI/> (the 2026-11-22 draft) on 2026-11-29 by `Krystal.Web/tools/spec_checklist.py`: 39 algorithms. Regenerating keeps each section's status line and the `>` notes under it, and each algorithm's checkbox and the `>` notes under it. `python Krystal.Web/tools/spec_status.py fileapi` reports where each algorithm is implemented and tested.

Reviewing a section: find each algorithm's implementation (its `@see` link), label its steps as below (`// 1.`, `// 1a.`, `// 1a.i.` with the step's text), fix or record divergences (a step left out on purpose as `// 3. (Skipped: <reason>.)` with a `DIFFERENCES.md` entry, a bug as a `// FIXME:`, a `[!shouldfail]` test and a `KNOWN-ISSUES.md` entry), tag the tests that cover it (`[fileapi:<anchor>]`), tick it, and set the section's status. A section without algorithms still has definitions and requirements to check against the code: note where they live in `>` lines under its status, and tag their tests with the definition's or the section's anchor.

Statuses: `unreviewed`, `in review`, `reviewed (<date>)`, `n/a (<reason>)`, and `outdated (<status>)` for a section whose algorithms changed in the specification since: regenerating unticks a changed algorithm with a `> changed since` note, and notes one that's gone with `> removed since`, for the section to be reviewed again. An algorithm is ticked once it's reviewed; one that doesn't apply is ticked with a `> n/a: <reason>` note. `python Krystal.Web/tools/spec_status.py fileapi --tick <section anchor>` ticks a section's algorithms and sets its status.

## [Abstract](https://w3c.github.io/FileAPI/#abstract)

Status: n/a (front matter)

## [Status of this document](https://w3c.github.io/FileAPI/#sotd)

Status: n/a (front matter)

## [1. Introduction](https://w3c.github.io/FileAPI/#intro)

Status: n/a (non-normative)

## [2. Terminology and Algorithms](https://w3c.github.io/FileAPI/#terminology)

Status: reviewed (2026-11-29)
> Blob::SliceBlob; times are milliseconds since the Unix Epoch (File.cpp's Now()).
<!-- definitions: terminate-an-algorithm UnixEpoch -->

- [x] [slice blob](https://w3c.github.io/FileAPI/#slice-blob) — The slice blob algorithm given a Blob blob, start, end, and contentType is used to refer to the following steps and returns a new Blob containing the bytes ranging from the start parameter up to but not including the end parameter. It must act as follows:
  - 1. Let originalSize be blob’s size.
  - 2. The start parameter, if non-null, is a value for the start point of a slice blob call, and must be treated as a byte-order position, with the zeroth position representing the first byte. User agents must normalize start according to the following:
    - 2a. If start is null, let relativeStart be 0.
    - 2b. If start is negative, let relativeStart be max((originalSize + start), 0).
    - 2c. Otherwise, let relativeStart be min(start, originalSize).
  - 3. The end parameter, if non-null. is a value for the end point of a slice blob call. User agents must normalize end according to the following:
    - 3a. If end is null, let relativeEnd be originalSize.
    - 3b. If end is negative, let relativeEnd be max((originalSize + end), 0).
    - 3c. Otherwise, let relativeEnd be min(end, originalSize).
  - 4. The contentType parameter, if non-null, is used to set the ASCII-encoded string in lower case representing the media type of the Blob. User agents must normalize contentType according to the following:
    - 4a. If contentType is null, let relativeContentType be set to the empty string.
    - 4b. Otherwise, let relativeContentType be set to contentType and run the substeps below:
      - 4b.i. If relativeContentType contains any characters outside the range of U+0020 to U+007E, then set relativeContentType to the empty string and return from these substeps.
      - 4b.ii. Convert every character in relativeContentType to ASCII lowercase.
  - 5. Let span be max((relativeEnd - relativeStart), 0).
  - 6. Return a new Blob object S with the following characteristics:
    - 6a. S refers to span consecutive bytes from blob’s associated byte sequence, beginning with the byte at byte-order position relativeStart.
    - 6b. S.size = span.
    - 6c. S.type = relativeContentType.

## [3. The Blob Interface and Binary Data](https://w3c.github.io/FileAPI/#blob-section)

Status: reviewed (2026-11-29)
> Blob.hpp/.cpp. Serialization is not planned, nor is get stream (streams).

- [x] [Blob objects are serializable objects. Their serialization steps, given value a…](https://w3c.github.io/FileAPI/#snapshot-state) — Blob objects are serializable objects. Their serialization steps, given value and serialized, are:
  - 1. Set serialized.[[SnapshotState]] to value’s snapshot state.
  - 2. Set serialized.[[ByteSequence]] to value’s underlying byte sequence.
  - 3. Set serialized.[[LowercaseTypeInput]] to the value of value’s type attribute.

- [x] [get stream (Blob)](https://w3c.github.io/FileAPI/#blob-get-stream) — A Blob blob has an associated get stream algorithm, which runs these steps:
  - 1. Let stream be a new ReadableStream created in blob’s relevant Realm.
  - 2. Set up stream with byte reading support.
  - 3. Run the following steps in parallel:
    - 3a. While not all bytes of blob have been read:
      - 3a.i. Let bytes be the byte sequence that results from reading a chunk from blob, or failure if a chunk cannot be read.
      - 3a.ii. Queue a global task on the file reading task source given blob’s relevant global object to perform the following steps:
        - 3a.ii.A. If bytes is failure, then error stream with a failure reason and abort these steps.
        - 3a.ii.B. Let chunk be a new Uint8Array wrapping an ArrayBuffer containing bytes. If creating the ArrayBuffer throws an exception, then error stream with that exception and abort these steps.
        - 3a.ii.C. Enqueue chunk in stream.
  - 4. Return stream.

### [3.1. Constructors](https://w3c.github.io/FileAPI/#constructorBlob)

Status: reviewed (2026-11-29)
> Blob::Create(parts, property bag).

- [x] [Blob()](https://w3c.github.io/FileAPI/#dom-blob-blob) — The Blob() constructor can be invoked with zero or more parameters. When the Blob() constructor is invoked, user agents must run the following steps:
  - 1. If invoked with zero parameters, return a new Blob object consisting of 0 bytes, with size set to 0, and with type set to the empty string.
  - 2. Let bytes be the result of processing blob parts given blobParts and options.
  - 3. If the type member of the options argument is not the empty string, run the following sub-steps:
    - 3a. Let t be the type dictionary member. If t contains any characters outside the range U+0020 to U+007E, then set t to the empty string and return from these substeps.
    - 3b. Convert every character in t to ASCII lowercase.
  - 4. Return a Blob object referring to bytes as its associated byte sequence, with its size set to the length of bytes, and its type set to the value of t from the substeps above.

#### [3.1.1. Constructor Parameters](https://w3c.github.io/FileAPI/#constructorParams)

Status: reviewed (2026-11-29)
> BuildBlobData and BlobBuilder (process blob parts), NormalizeLineEndingsToNative; BlobPropertyBag.
<!-- definitions: dfn-blobParts dfn-BPtype dom-blobpropertybag-endings -->

- [x] [process blob parts](https://w3c.github.io/FileAPI/#process-blob-parts) — To process blob parts given a sequence of BlobPart’s parts and BlobPropertyBag options, run the following steps:
  - 1. Let bytes be an empty sequence of bytes.
  - 2. For each element in parts:
    - 2a. If element is a USVString, run the following substeps:
      - 2a.i. Let s be element.
      - 2a.ii. If the endings member of options is "native", set s to the result of converting line endings to native of element.
      - 2a.iii. Append the result of UTF-8 encoding s to bytes.
    - 2b. If element is a BufferSource, get a copy of the bytes held by the buffer source, and append those bytes to bytes.
    - 2c. If element is a Blob, append the bytes it represents to bytes.
  - 3. Return bytes.

- [x] [convert line endings to native](https://w3c.github.io/FileAPI/#convert-line-endings-to-native) — To convert line endings to native in a string s, run the following steps:
  - 1. Let native line ending be the code point U+000A LF.
  - 2. If the underlying platform’s conventions are to represent newlines as a carriage return and line feed sequence, set native line ending to the code point U+000D CR followed by the code point U+000A LF.
  - 3. Set result to the empty string.
  - 4. Let position be a position variable for s, initially pointing at the start of s.
  - 5. Let token be the result of collecting a sequence of code points that are not equal to U+000A LF or U+000D CR from s given position.
  - 6. Append token to result.
  - 7. While position is not past the end of s:
    - 7a. If the code point at position within s equals U+000D CR:
      - 7a.i. Append native line ending to result.
      - 7a.ii. Advance position by 1.
      - 7a.iii. If position is not past the end of s and the code point at position within s equals U+000A LF advance position by 1.
    - 7b. Otherwise if the code point at position within s equals U+000A LF, advance position by 1 and append native line ending to result.
    - 7c. Let token be the result of collecting a sequence of code points that are not equal to U+000A LF or U+000D CR from s given position.
    - 7d. Append token to result.
  - 8. Return result.

### [3.2. Attributes](https://w3c.github.io/FileAPI/#attributes-blob)

Status: reviewed (2026-11-29)
> Blob::Size and Type; every blob's type is normalized, the user agent's too.
<!-- definitions: dfn-size dfn-type -->

### [3.3. Methods and Parameters](https://w3c.github.io/FileAPI/#methodsandparams-blob)

Status: n/a (heading only)

#### [3.3.1. The slice() method](https://w3c.github.io/FileAPI/#slice-method-algo)

Status: reviewed (2026-11-29)
> Blob::Slice.

- [x] [Blob.slice()](https://w3c.github.io/FileAPI/#dfn-slice) — The slice() method returns a new Blob object with bytes ranging from the optional start parameter up to but not including the optional end parameter, and with a type attribute that is the value of the optional contentType parameter. It must act as follows:
  - 1. Let sliceStart, sliceEnd, and sliceContentType be null.
  - 2. If start is given, set sliceStart to start.
  - 3. If end is given, set sliceEnd to end.
  - 4. If contentType is given, set sliceContentType to contentType.
  - 5. Return the result of slice blob given this, sliceStart, sliceEnd, and sliceContentType.

#### [3.3.2. The stream() method](https://w3c.github.io/FileAPI/#stream-method-algo)

Status: n/a (not planned: streams)

- [x] [Blob.stream()](https://w3c.github.io/FileAPI/#dom-blob-stream) — The stream() method, when invoked, must return the result of calling get stream on this.

#### [3.3.3. The text() method](https://w3c.github.io/FileAPI/#text-method-algo)

Status: reviewed (2026-11-29)
> Blob::Text: read at once, settled on the file reading task source (DIFFERENCES.md).

- [x] [Blob.text()](https://w3c.github.io/FileAPI/#dom-blob-text) — The text() method, when invoked, must run these steps:
  - 1. Let stream be the result of calling get stream on this.
  - 2. Let reader be the result of getting a reader from stream. If that threw an exception, return a new promise rejected with that exception.
  - 3. Let promise be the result of reading all bytes from stream with reader.
  - 4. Return the result of transforming promise by a fulfillment handler that returns the result of running UTF-8 decode on its first argument.

#### [3.3.4. The arrayBuffer() method](https://w3c.github.io/FileAPI/#arraybuffer-method-algo)

Status: n/a (JavaScript-only: bytes() is its C++ form)

- [x] [Blob.arrayBuffer()](https://w3c.github.io/FileAPI/#dom-blob-arraybuffer) — The arrayBuffer() method, when invoked, must run these steps:
  - 1. Let stream be the result of calling get stream on this.
  - 2. Let reader be the result of getting a reader from stream. If that threw an exception, return a new promise rejected with that exception.
  - 3. Let promise be the result of reading all bytes from stream with reader.
  - 4. Return the result of transforming promise by a fulfillment handler that returns a new ArrayBuffer whose contents are its first argument.

#### [3.3.5. The bytes() method](https://w3c.github.io/FileAPI/#bytes-method-algo)

Status: reviewed (2026-11-29)
> Blob::Bytes: read at once, settled on the file reading task source (DIFFERENCES.md).

- [x] [Blob.bytes()](https://w3c.github.io/FileAPI/#dom-blob-bytes) — The bytes() method, when invoked, must run these steps:
  - 1. Let stream be the result of calling get stream on this.
  - 2. Let reader be the result of getting a reader from stream. If that threw an exception, return a new promise rejected with that exception.
  - 3. Let promise be the result of reading all bytes from stream with reader.
  - 4. Return the result of transforming promise by a fulfillment handler that returns a new Uint8Array wrapping an ArrayBuffer containing its first argument.

#### [3.3.6. The textStream() method](https://w3c.github.io/FileAPI/#text-stream-method-algo)

Status: n/a (not planned: streams)

- [x] [Blob.textStream()](https://w3c.github.io/FileAPI/#dom-blob-textstream) — The textStream() method steps are:
  - 1. Let stream be the result of calling get stream on this.
  - 2. Let decoder be a new TextDecoderStream in this’s relevant realm.
  - 3. Set up decoder with UTF-8.
  - 4. Return the result of calling stream, piped through decoder.

## [4. The File Interface](https://w3c.github.io/FileAPI/#file-section)

Status: reviewed (2026-11-29)
> File.hpp/.cpp. Serialization is not planned.

- [x] [File objects are serializable objects. Their serialization steps, given value a…](https://w3c.github.io/FileAPI/#file-type-guidelines) — File objects are serializable objects. Their serialization steps, given value and serialized, are:
  - 1. Set serialized.[[SnapshotState]] to value’s snapshot state.
  - 2. Set serialized.[[ByteSequence]] to value’s underlying byte sequence.
  - 3. Set serialized.[[Name]] to the value of value’s name attribute.
  - 4. Set serialized.[[LastModified]] to the value of value’s lastModified attribute.
  - 5. Set serialized.[[LowercaseTypeInput]] to the value of value’s type attribute.

- [x] [Their deserialization steps, given value and serialized,](https://w3c.github.io/FileAPI/#file-type-guidelines) — Their deserialization steps, given value and serialized, are:
  - 1. Set value’s snapshot state to serialized.[[SnapshotState]].
  - 2. Set value’s underlying byte sequence to serialized.[[ByteSequence]].
  - 3. Initialize the value of value’s name attribute to serialized.[[Name]].
  - 4. Initialize the value of value’s lastModified attribute to serialized.[[LastModified]].
  - 5. Initialize the value of value’s type attribute to serialized.[[LowercaseTypeInput]].

### [4.1. Constructor](https://w3c.github.io/FileAPI/#file-constructor)

Status: reviewed (2026-11-29)
> File::Create(parts, name, property bag).

- [x] [File](https://w3c.github.io/FileAPI/#dfn-file) — The File constructor is invoked with two or three parameters, depending on whether the optional dictionary parameter is used. When the File() constructor is invoked, user agents must run the following steps:
  - 1. Let bytes be the result of processing blob parts given fileBits and options.
  - 2. Let n be the fileName argument to the constructor.
  - 3. Process FilePropertyBag dictionary argument by running the following substeps:
    - 3a. If the type member is provided and is not the empty string, let t be set to the type dictionary member. If t contains any characters outside the range U+0020 to U+007E, then set t to the empty string and return from these substeps.
    - 3b. Convert every character in t to ASCII lowercase.
    - 3c. If the lastModified member is provided, let d be set to the lastModified dictionary member. If it is not provided, set d to the current date and time represented as the number of milliseconds since the Unix Epoch (which is the equivalent of Date.now() [ECMA-262]).
  - 4. Return a new File object F such that:
    - 4b. F refers to the bytes byte sequence.
    - 4c. F.size is set to the number of total bytes in bytes.
    - 4d. F.name is set to n.
    - 4e. F.type is set to t.
    - 4f. F.lastModified is set to d.

#### [4.1.1. Constructor Parameters](https://w3c.github.io/FileAPI/#file-constructor-params)

Status: reviewed (2026-11-29)
> File::Create's parameters and File::PropertyBag.
<!-- definitions: dfn-fileBits dfn-fileName dfn-FPdate -->

### [4.2. Attributes](https://w3c.github.io/FileAPI/#file-attrs)

Status: reviewed (2026-11-29)
> File::Name and LastModified (a file on disk's modification time).
<!-- definitions: dfn-name dfn-lastModified -->

## [5. The FileList Interface](https://w3c.github.io/FileAPI/#filelist-section)

Status: reviewed (2026-11-29)
> FileList.hpp/.cpp. Serialization is not planned.

- [x] [FileList objects are serializable objects. Their serialization steps, given val…](https://w3c.github.io/FileAPI/#filelist-section) — FileList objects are serializable objects. Their serialization steps, given value and serialized, are:
  - 1. Set serialized.[[Files]] to an empty list.
  - 2. For each file in value, append the sub-serialization of file to serialized.[[Files]].

### [5.1. Attributes](https://w3c.github.io/FileAPI/#attributes-filelist)

Status: reviewed (2026-11-29)
> FileList::Length.
<!-- definitions: dfn-length -->

### [5.2. Methods and Parameters](https://w3c.github.io/FileAPI/#filelist-methods-params)

Status: reviewed (2026-11-29)
> FileList::Item.
<!-- definitions: dfn-item dfn-index -->

## [6. Reading Data](https://w3c.github.io/FileAPI/#reading-data-section)

Status: n/a (heading only)

### [6.1. The File Reading Task Source](https://w3c.github.io/FileAPI/#blobreader-task-source)

Status: reviewed (2026-11-29)
> html::TaskSource::FileReading.
<!-- definitions: fileReadingTaskSource -->

### [6.2. The FileReader API](https://w3c.github.io/FileAPI/#APIASynch)

Status: n/a (not planned: FileReader)
<!-- definitions: filereader-state filereader-result filereader-error dom-filereader-readystate -->

- [x] [FileReader.FileReader()](https://w3c.github.io/FileAPI/#filereaderConstrctr) — The FileReader() constructor, when invoked, must return a new FileReader object.

- [x] [FileReader.result](https://w3c.github.io/FileAPI/#dom-filereader-result) — The result attribute’s getter, when invoked, must return this’s result.

- [x] [FileReader.error](https://w3c.github.io/FileAPI/#dom-filereader-error) — The error attribute’s getter, when invoked, must return this’s error.

- [x] [read operation](https://w3c.github.io/FileAPI/#readOperation) — A FileReader fr has an associated read operation algorithm, which given blob, a type and an optional encodingLabel, runs the following steps:
  - 1. If fr’s state is "loading", throw an InvalidStateError DOMException.
  - 2. Set fr’s state to "loading".
  - 3. Set fr’s result to null.
  - 4. Set fr’s error to null.
  - 5. Let stream be the result of calling get stream on blob.
  - 6. Let reader be the result of getting a reader from stream.
  - 7. Let bytes be an empty byte sequence.
  - 8. Let chunkPromise be the result of reading a chunk from stream with reader.
  - 9. Let isFirstChunk be true.
  - 10. In parallel, while true:
    - 10a. Wait for chunkPromise to be fulfilled or rejected.
    - 10b. If chunkPromise is fulfilled, and isFirstChunk is true, queue a task to fire a progress event called loadstart at fr.
    - 10c. Set isFirstChunk to false.
    - 10d. If chunkPromise is fulfilled with an object whose done property is false and whose value property is a Uint8Array object, run these steps:
      - 10d.i. Let bs be the byte sequence represented by the Uint8Array object.
      - 10d.ii. Append bs to bytes.
      - 10d.iii. If roughly 50ms have passed since these steps were last invoked, queue a task to fire a progress event called progress at fr.
      - 10d.iv. Set chunkPromise to the result of reading a chunk from stream with reader.
    - 10e. Otherwise, if chunkPromise is fulfilled with an object whose done property is true, queue a task to run the following steps and abort this algorithm:
      - 10e.i. Set fr’s state to "done".
      - 10e.ii. Let result be the result of package data given bytes, type, blob’s type, and encodingLabel.
      - 10e.iii. If package data threw an exception error:
        - 10e.iii.A. Set fr’s error to error.
        - 10e.iii.B. Fire a progress event called error at fr.
      - 10e.iv. Else:
        - 10e.iv.A. Set fr’s result to result.
        - 10e.iv.B. Fire a progress event called load at the fr.
      - 10e.v. If fr’s state is not "loading", fire a progress event called loadend at the fr.
    - 10f. Otherwise, if chunkPromise is rejected with an error error, queue a task to run the following steps and abort this algorithm:
      - 10f.i. Set fr’s state to "done".
      - 10f.ii. Set fr’s error to error.
      - 10f.iii. Fire a progress event called error at fr.
      - 10f.iv. If fr’s state is not "loading", fire a progress event called loadend at fr.

#### [6.2.1. Event Handler Content Attributes](https://w3c.github.io/FileAPI/#event-handler-attributes-section)

Status: n/a (not planned: FileReader)

#### [6.2.2. FileReader States](https://w3c.github.io/FileAPI/#blobreader-state)

Status: n/a (not planned: FileReader)

#### [6.2.3. Reading a File or Blob](https://w3c.github.io/FileAPI/#reading-a-file)

Status: n/a (not planned: FileReader)
<!-- definitions: asynchronous-read-methods read-method -->

##### [6.2.3.1. The readAsDataURL() method](https://w3c.github.io/FileAPI/#readAsDataURL)

Status: n/a (not planned: FileReader)

- [x] [FileReader.readAsDataURL(blob)](https://w3c.github.io/FileAPI/#dfn-readAsDataURL) — The readAsDataURL(blob) method, when invoked, must initiate a read operation for blob with DataURL.

##### [6.2.3.2. The readAsText() method](https://w3c.github.io/FileAPI/#readAsDataText)

Status: n/a (not planned: FileReader)

- [x] [FileReader.readAsText(blob, encoding)](https://w3c.github.io/FileAPI/#dfn-readAsText) — The readAsText(blob, encoding) method, when invoked, must initiate a read operation for blob with Text and encoding.

##### [6.2.3.3. The readAsArrayBuffer()](https://w3c.github.io/FileAPI/#readAsArrayBuffer)

Status: n/a (not planned: FileReader)

- [x] [FileReader.readAsArrayBuffer(blob)](https://w3c.github.io/FileAPI/#dfn-readAsArrayBuffer) — The readAsArrayBuffer(blob) method, when invoked, must initiate a read operation for blob with ArrayBuffer.

##### [6.2.3.4. The readAsBinaryString() method](https://w3c.github.io/FileAPI/#readAsBinaryString)

Status: n/a (not planned: FileReader)

- [x] [FileReader.readAsBinaryString(blob)](https://w3c.github.io/FileAPI/#dfn-readAsBinaryString) — The readAsBinaryString(blob) method, when invoked, must initiate a read operation for blob with BinaryString.

##### [6.2.3.5. The abort() method](https://w3c.github.io/FileAPI/#abort)

Status: n/a (not planned: FileReader)

- [x] [FileReader.abort()](https://w3c.github.io/FileAPI/#dfn-abort) — When the abort() method is called, the user agent must run the steps below:
  - 1. If this’s state is "empty" or if this’s state is "done" set this’s result to null and terminate this algorithm.
  - 2. If this’s state is "loading" set this’s state to "done" and set this’s result to null.
  - 3. If there are any tasks from this on the file reading task source in an affiliated task queue, then remove those tasks from that task queue.
  - 4. Terminate the algorithm for the read method being processed.
  - 5. Fire a progress event called abort at this.
  - 6. If this’s state is not "loading", fire a progress event called loadend at this.

### [6.3. Packaging data](https://w3c.github.io/FileAPI/#packaging-data)

Status: n/a (not planned: FileReader)

- [x] [package data (Blob)](https://w3c.github.io/FileAPI/#blob-package-data) — A Blob has an associated package data algorithm, given bytes, a type, a mimeType, and an optional encodingLabel, which switches on type and runs the associated steps:
  - • DataURL: Return bytes as a DataURL [RFC2397] subject to the considerations below: Use mimeType as part of the Data URL if it is not the empty string in keeping with the Data URL specification [RFC2397].; Otherwise, return a Data URL without a media-type. [RFC2397].
  - • Text:
    - 1. Let encoding be failure.
    - 2. If the encodingLabel is present, set encoding to the result of getting an encoding from encodingLabel.
    - 3. If encoding is failure:
      - 3a. Let type be the result of parse a MIME type given mimeType.
      - 3b. If type is not failure, set encoding to the result of getting an encoding from type’s parameters["charset"].
    - 4. If encoding is failure, then set encoding to UTF-8.
    - 5. Decode bytes using fallback encoding encoding, and return the result.
  - • ArrayBuffer: Return a new ArrayBuffer whose contents are bytes.
  - • BinaryString: Return bytes as a binary string, in which every byte is represented by a code unit of equal value [0..255].

### [6.4. Events](https://w3c.github.io/FileAPI/#events)

Status: n/a (not planned: FileReader)
<!-- definitions: fire-a-progress-event -->

#### [6.4.1. Event Summary](https://w3c.github.io/FileAPI/#event-summary)

Status: n/a (not planned: FileReader)

#### [6.4.2. Summary of Event Invariants](https://w3c.github.io/FileAPI/#eventInvariants)

Status: n/a (not planned: FileReader)

### [6.5. Reading on Threads](https://w3c.github.io/FileAPI/#readingOnThreads)

Status: n/a (not planned: FileReaderSync and workers)

#### [6.5.1. The FileReaderSync API](https://w3c.github.io/FileAPI/#FileReaderSync)

Status: n/a (not planned: FileReaderSync and workers)
<!-- definitions: read-method-sync -->

##### [6.5.1.1. Constructors](https://w3c.github.io/FileAPI/#filereadersyncConstrctr)

Status: n/a (not planned: FileReaderSync and workers)

##### [6.5.1.2. The readAsText()](https://w3c.github.io/FileAPI/#readAsTextSync)

Status: n/a (not planned: FileReaderSync and workers)

- [x] [FileReaderSync.readAsText(blob, encoding)](https://w3c.github.io/FileAPI/#dfn-readAsTextSync) — The readAsText(blob, encoding) method, when invoked, must run these steps:
  - 1. Let stream be the result of calling get stream on blob.
  - 2. Let reader be the result of getting a reader from stream.
  - 3. Let promise be the result of reading all bytes from stream with reader.
  - 4. Wait for promise to be fulfilled or rejected.
  - 5. If promise fulfilled with a byte sequence bytes:
    - 5a. Return the result of package data given bytes, Text, blob’s type, and encoding.
  - 6. Throw promise’s rejection reason.

##### [6.5.1.3. The readAsDataURL() method](https://w3c.github.io/FileAPI/#readAsDataURLSync-section)

Status: n/a (not planned: FileReaderSync and workers)

- [x] [FileReaderSync.readAsDataURL(blob)](https://w3c.github.io/FileAPI/#dfn-readAsDataURLSync) — The readAsDataURL(blob) method, when invoked, must run these steps:
  - 1. Let stream be the result of calling get stream on blob.
  - 2. Let reader be the result of getting a reader from stream.
  - 3. Let promise be the result of reading all bytes from stream with reader.
  - 4. Wait for promise to be fulfilled or rejected.
  - 5. If promise fulfilled with a byte sequence bytes:
    - 5a. Return the result of package data given bytes, DataURL, and blob’s type.
  - 6. Throw promise’s rejection reason.

##### [6.5.1.4. The readAsArrayBuffer() method](https://w3c.github.io/FileAPI/#readAsArrayBufferSyncSection)

Status: n/a (not planned: FileReaderSync and workers)

- [x] [FileReaderSync.readAsArrayBuffer(blob)](https://w3c.github.io/FileAPI/#dfn-readAsArrayBufferSync) — The readAsArrayBuffer(blob) method, when invoked, must run these steps:
  - 1. Let stream be the result of calling get stream on blob.
  - 2. Let reader be the result of getting a reader from stream.
  - 3. Let promise be the result of reading all bytes from stream with reader.
  - 4. Wait for promise to be fulfilled or rejected.
  - 5. If promise fulfilled with a byte sequence bytes:
    - 5a. Return the result of package data given bytes, ArrayBuffer, and blob’s type.
  - 6. Throw promise’s rejection reason.

##### [6.5.1.5. The readAsBinaryString() method](https://w3c.github.io/FileAPI/#readAsBinaryStringSyncSection)

Status: n/a (not planned: FileReaderSync and workers)

- [x] [FileReaderSync.readAsBinaryString(blob)](https://w3c.github.io/FileAPI/#dfn-readAsBinaryStringSync) — The readAsBinaryString(blob) method, when invoked, must run these steps:
  - 1. Let stream be the result of calling get stream on blob.
  - 2. Let reader be the result of getting a reader from stream.
  - 3. Let promise be the result of reading all bytes from stream with reader.
  - 4. Wait for promise to be fulfilled or rejected.
  - 5. If promise fulfilled with a byte sequence bytes:
    - 5a. Return the result of package data given bytes, BinaryString, and blob’s type.
  - 6. Throw promise’s rejection reason.

## [7. Errors and Exceptions](https://w3c.github.io/FileAPI/#ErrorAndException)

Status: reviewed (2026-11-29)
> Reads fail with NotFoundError or NotReadableError (ReadFileRange).
<!-- definitions: file-error-read -->

### [7.1. Throwing an Exception or Returning an Error](https://w3c.github.io/FileAPI/#dfn-error-codes)

Status: reviewed (2026-11-29)
> ReadFileRange; SecurityError isn't needed, as there are no limits on reads.
<!-- definitions: failureReason -->

## [8. A URL for Blob and MediaSource reference](https://w3c.github.io/FileAPI/#url)

Status: n/a (heading only)

### [8.1. Introduction](https://w3c.github.io/FileAPI/#url-intro)

Status: n/a (non-normative)

### [8.2. Model](https://w3c.github.io/FileAPI/#url-model)

Status: reviewed (2026-11-29)
> BlobUrlStore.hpp/.cpp: a store for the user agent, of blobs and their documents; blob:null/<uuid> URLs (DIFFERENCES.md).
<!-- definitions: BlobURLStore blob-url-entry blob-url-entry-object blob-url-entry-environment blob-url -->

- [x] [obtain a blob object](https://w3c.github.io/FileAPI/#blob-url-obtain-object) — To obtain a blob object given a blob URL entry blobUrlEntry and an environment, "top-level-navigation", or "top-level-self-fetch" environment, perform the following steps. They return an object.
  - 1. Let isAuthorized be true.
  - 2. If environment is an environment, then set isAuthorized to the result of checking for same-partition blob URL usage with blobUrlEntry and environment.
  - 3. If isAuthorized is false, then return failure.
  - 4. Return blobUrlEntry’s object.

- [x] [generate a new blob URL](https://w3c.github.io/FileAPI/#unicodeBlobURL) — To generate a new blob URL, run the following steps:
  - 1. Let result be the empty string.
  - 2. Append the string "blob:" to result.
  - 3. Let settings be the current settings object
  - 4. Let origin be settings’s origin.
  - 5. Let serialized be the ASCII serialization of origin.
  - 6. If serialized is "null", set it to an implementation-defined value.
  - 7. Append serialized to result.
  - 8. Append U+002F SOLIDUS (/) to result.
  - 9. Generate a UUID [RFC4122] as a string and append it to result.
  - 10. Return result.

- [x] [add an entry to the blob URL store (blob url store)](https://w3c.github.io/FileAPI/#add-an-entry) — To add an entry to the blob URL store for a given object, run the following steps:
  - 1. Let store be the user agent’s blob URL store.
  - 2. Let url be the result of generating a new blob URL.
  - 3. Let entry be a new blob URL entry consisting of object and the current settings object.
  - 4. Set store[url] to entry.
  - 5. Return url.

- [x] [remove an entry from the blob URL store (blob url store)](https://w3c.github.io/FileAPI/#removeTheEntry) — To remove an entry from the blob URL store for a given url, run the following steps:
  - 1. Let store be the user agent’s blob URL store;
  - 2. Let url string be the result of serializing url.
  - 3. Remove store[url string].

### [8.3. Dereferencing Model for blob URLs](https://w3c.github.io/FileAPI/#requestResponseModel)

Status: reviewed (2026-11-29)
> BlobUrlStore::Resolve and Fetch, from CachedResource and DocumentLoader.

- [x] [resolve a blob URL](https://w3c.github.io/FileAPI/#blob-url-resolve) — To resolve a blob URL given a URL url:
  - 1. Assert: url’s scheme is "blob".
  - 2. Let store be the user agent’s blob URL store.
  - 3. Let url string be the result of serializing url with the exclude fragment flag set.
  - 4. If store[url string] exists, return store[url string]; otherwise return failure.

#### [8.3.1. Origin of blob URLs](https://w3c.github.io/FileAPI/#originOfBlobURL)

Status: n/a (no origins)

#### [8.3.2. Access restrictions on blob URLs](https://w3c.github.io/FileAPI/#partitioningOfBlobUrls)

Status: n/a (no origins, so no partitions; DIFFERENCES.md)

- [x] [check for same-partition blob URL usage](https://w3c.github.io/FileAPI/#check-for-same-partition-blob-url-usage) — To check for same-partition blob URL usage given a blob URL entry blobUrlEntry and an environment environment, perform the following steps. They return a boolean.
  - 1. Let blobStorageKey be the result of obtaining a storage key for non-storage purposes with blobUrlEntry’s environment.
  - 2. Let environmentStorageKey be the result of obtaining a storage key for non-storage purposes with environment.
  - 3. If blobStorageKey is not equal to environmentStorageKey, then return false.
  - 4. Return true.

#### [8.3.3. Lifetime of blob URLs](https://w3c.github.io/FileAPI/#lifeTime)

Status: reviewed (2026-11-29)
> BlobUrlStore::DocumentWillUnload, from FrameLoader::DispatchUnloadEvents.

- [x] [This specification extends the unloading document cleanup steps with the follow…](https://w3c.github.io/FileAPI/#lifeTime) — This specification extends the unloading document cleanup steps with the following steps:
  - 1. Let environment be the Document’s relevant settings object.
  - 2. Let store be the user agent’s blob URL store;
  - 3. Remove from store any entries for which the value’s environment is equal to environment.

### [8.4. Creating and Revoking a blob URL](https://w3c.github.io/FileAPI/#creating-revoking)

Status: reviewed (2026-11-29)
> BlobUrlStore::CreateObjectUrl and RevokeObjectUrl (no URL interface; DIFFERENCES.md).

- [x] [URL.createObjectURL(obj)](https://w3c.github.io/FileAPI/#dfn-createObjectURL) — The createObjectURL(obj) static method must return the result of adding an entry to the blob URL store for obj.

- [x] [URL.revokeObjectURL(url)](https://w3c.github.io/FileAPI/#dfn-revokeObjectURL) — The revokeObjectURL(url) static method must run these steps:
  - 1. Let urlRecord be the result of parsing url.
  - 2. If urlRecord’s scheme is not "blob", return.
  - 3. Let entry be urlRecord’s blob URL entry.
  - 4. If entry is null, then return.
  - 5. Let isAuthorized be the result of checking for same-partition blob URL usage with entry and the current settings object.
  - 6. If isAuthorized is false, then return.
  - 7. Remove an entry from the Blob URL Store for url.

#### [8.4.1. Examples of blob URL Creation and Revocation](https://w3c.github.io/FileAPI/#examplesOfCreationRevocation)

Status: n/a (examples)

## [9. Security and Privacy Considerations](https://w3c.github.io/FileAPI/#security-discussion)

Status: n/a (non-normative)

## [10. Requirements and Use Cases](https://w3c.github.io/FileAPI/#requirements)

Status: n/a (non-normative)

## [Acknowledgements](https://w3c.github.io/FileAPI/#acknowledgements-section)

Status: n/a (back matter)

## [Conformance](https://w3c.github.io/FileAPI/#w3c-conformance)

Status: n/a (back matter)

### [Document conventions](https://w3c.github.io/FileAPI/#w3c-conventions)

Status: n/a (back matter)

### [Conformant Algorithms](https://w3c.github.io/FileAPI/#w3c-conformant-algorithms)

Status: n/a (back matter)

## [Index](https://w3c.github.io/FileAPI/#index)

Status: n/a (back matter)

### [Terms defined by this specification](https://w3c.github.io/FileAPI/#index-defined-here)

Status: n/a (back matter)

### [Terms defined by reference](https://w3c.github.io/FileAPI/#index-defined-elsewhere)

Status: n/a (back matter)

## [References](https://w3c.github.io/FileAPI/#references)

Status: n/a (back matter)

### [Normative References](https://w3c.github.io/FileAPI/#normative)

Status: n/a (back matter)

### [Non-Normative References](https://w3c.github.io/FileAPI/#informative)

Status: n/a (back matter)

## [IDL Index](https://w3c.github.io/FileAPI/#idl-index)

Status: n/a (back matter)

## [Issues Index](https://w3c.github.io/FileAPI/#issues-index)

Status: n/a (back matter)
