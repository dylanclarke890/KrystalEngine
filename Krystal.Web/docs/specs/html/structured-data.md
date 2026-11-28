# HTML review checklist: 2.7 Safe passing of structured data

Generated from <https://html.spec.whatwg.org/> (https://html.spec.whatwg.org/commit-snapshots/30f7046075a1c19999caef3a52388f64d96acad7/) on 2026-11-28 by `Krystal.Web/tools/spec_checklist.py`: 8 algorithms. Regenerating keeps each section's status line and the `>` notes under it, and each algorithm's checkbox and the `>` notes under it. `python Krystal.Web/tools/spec_status.py html structured-data` reports where each algorithm is implemented and tested.

Reviewing a section: find each algorithm's implementation (its `@see` link), label its steps as below (`// 1.`, `// 1a.`, `// 1a.i.` with the step's text), fix or record divergences (a step left out on purpose as `// 3. (Skipped: <reason>.)` with a `DIFFERENCES.md` entry, a bug as a `// FIXME:`, a `[!shouldfail]` test and a `KNOWN-ISSUES.md` entry), tag the tests that cover it (`[html:<anchor>]`), tick it, and set the section's status. A section without algorithms still has definitions and requirements to check against the code: note where they live in `>` lines under its status, and tag their tests with the definition's or the section's anchor.

Statuses: `unreviewed`, `in review`, `reviewed (<date>)`, `n/a (<reason>)`, and `outdated (<status>)` for a section whose algorithms changed in the specification since: regenerating unticks a changed algorithm with a `> changed since` note, and notes one that's gone with `> removed since`, for the section to be reviewed again. An algorithm is ticked once it's reviewed; one that doesn't apply is ticked with a `> n/a: <reason>` note. `python Krystal.Web/tools/spec_status.py html --tick <section anchor>` ticks a section's algorithms and sets its status.

### [2.7 Safe passing of structured data](https://html.spec.whatwg.org/multipage/structured-data.html#safe-passing-of-structured-data)

Status: n/a (no JavaScript values)

#### [2.7.1 Serializable objects](https://html.spec.whatwg.org/multipage/structured-data.html#serializable-objects)

Status: n/a (no JavaScript values)
<!-- definitions: serializable serialization-steps deserialization-steps -->

#### [2.7.2 Transferable objects](https://html.spec.whatwg.org/multipage/structured-data.html#transferable-objects)

Status: n/a (no JavaScript values)
<!-- definitions: transferable transfer-steps transfer-receiving-steps detached -->

#### [2.7.3 Restricting to the same agent cluster](https://html.spec.whatwg.org/multipage/structured-data.html#restricting-to-the-same-agent-cluster)

Status: n/a (no JavaScript values)
<!-- definitions: sameagentcluster -->

- [x] [restrict](https://html.spec.whatwg.org/multipage/structured-data.html#restrict-to-the-same-agent-cluster) — To restrict a Record record to the same agent cluster, set record.[[AgentCluster]] to the surrounding agent's agent cluster.

#### [2.7.4 StructuredSerializeInternal ( value, forStorage [ , memory ] )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserializeinternal)

Status: n/a (no JavaScript values)
<!-- definitions: sub-serialization -->

- [ ] [2.7.4 StructuredSerializeInternal ( value, forStorage [ , memory ] )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserializeinternal) — 2.7.4 StructuredSerializeInternal ( value, forStorage [ , memory ] )
  - 1. If memory was not supplied, let memory be an empty map.
  - 2. If memory[value] exists, then return memory[value].
  - 3. Let deep be false.
  - 4. Let sameAgentCluster be false.
  - 5. If value is undefined, null, a Boolean, a Number, a BigInt, or a String, then return { [[Type]]: "primitive", [[Value]]: value }.
  - 6. If value is a Symbol, then throw a "DataCloneError" DOMException.
  - 7. Let serialized be an uninitialized value.
  - 8. If value has a [[BooleanData]] internal slot, then set serialized to { [[Type]]: "Boolean", [[BooleanData]]: value.[[BooleanData]] }.
  - 9. Otherwise, if value has a [[NumberData]] internal slot, then set serialized to { [[Type]]: "Number", [[NumberData]]: value.[[NumberData]] }.
  - 10. Otherwise, if value has a [[BigIntData]] internal slot, then set serialized to { [[Type]]: "BigInt", [[BigIntData]]: value.[[BigIntData]] }.
  - 11. Otherwise, if value has a [[StringData]] internal slot, then set serialized to { [[Type]]: "String", [[StringData]]: value.[[StringData]] }.
  - 12. Otherwise, if value has a [[DateValue]] internal slot, then set serialized to { [[Type]]: "Date", [[DateValue]]: value.[[DateValue]] }.
  - 13. Otherwise, if value has a [[RegExpMatcher]] internal slot, then set serialized to { [[Type]]: "RegExp", [[RegExpMatcher]]: value.[[RegExpMatcher]], [[OriginalSource]]: value.[[OriginalSource]], [[OriginalFlags]]: value.[[OriginalFlags]] }.
  - 14. Otherwise, if value has an [[ArrayBufferData]] internal slot:
    - 14a. If IsSharedArrayBuffer(value) is true:
      - 14a.i. If the current settings object's cross-origin isolated capability is false, then throw a "DataCloneError" DOMException.
      - 14a.ii. If value has an [[ArrayBufferMaxByteLength]] internal slot, then set serialized to { [[Type]]: "GrowableSharedArrayBuffer", [[ArrayBufferData]]: value.[[ArrayBufferData]], [[ArrayBufferByteLengthData]]: value.[[ArrayBufferByteLengthData]], [[ArrayBufferMaxByteLength]]: value.[[ArrayBufferMaxByteLength]] }.
      - 14a.iii. Otherwise, set serialized to { [[Type]]: "SharedArrayBuffer", [[ArrayBufferData]]: value.[[ArrayBufferData]], [[ArrayBufferByteLength]]: value.[[ArrayBufferByteLength]] }.
      - 14a.iv. Set sameAgentCluster to true.
    - 14b. Otherwise:
      - 14b.i. If IsDetachedBuffer(value) is true, then throw a "DataCloneError" DOMException.
      - 14b.ii. Let size be value.[[ArrayBufferByteLength]].
      - 14b.iii. Let dataCopy be ? CreateByteDataBlock(size).
      - 14b.iv. Perform CopyDataBlockBytes(dataCopy, 0, value.[[ArrayBufferData]], 0, size).
      - 14b.v. If value has an [[ArrayBufferMaxByteLength]] internal slot, then set serialized to { [[Type]]: "ResizableArrayBuffer", [[ArrayBufferData]]: dataCopy, [[ArrayBufferByteLength]]: size, [[ArrayBufferMaxByteLength]]: value.[[ArrayBufferMaxByteLength]] }.
      - 14b.vi. Otherwise, set serialized to { [[Type]]: "ArrayBuffer", [[ArrayBufferData]]: dataCopy, [[ArrayBufferByteLength]]: size }.
  - 15. Otherwise, if value has a [[ViewedArrayBuffer]] internal slot:
    - 15a. If IsArrayBufferViewOutOfBounds(value) is true, then throw a "DataCloneError" DOMException.
    - 15b. Let buffer be the value of value's [[ViewedArrayBuffer]] internal slot.
    - 15c. Let bufferSerialized be ? StructuredSerializeInternal(buffer, forStorage, memory).
    - 15d. Assert: bufferSerialized.[[Type]] is "ArrayBuffer", "ResizableArrayBuffer", "SharedArrayBuffer", or "GrowableSharedArrayBuffer".
    - 15e. If value has a [[DataView]] internal slot, then set serialized to { [[Type]]: "ArrayBufferView", [[Constructor]]: "DataView", [[ArrayBufferSerialized]]: bufferSerialized, [[ByteLength]]: value.[[ByteLength]], [[ByteOffset]]: value.[[ByteOffset]] }.
    - 15f. Otherwise:
      - 15f.i. Assert: value has a [[TypedArrayName]] internal slot.
      - 15f.ii. Set serialized to { [[Type]]: "ArrayBufferView", [[Constructor]]: value.[[TypedArrayName]], [[ArrayBufferSerialized]]: bufferSerialized, [[ByteLength]]: value.[[ByteLength]], [[ByteOffset]]: value.[[ByteOffset]], [[ArrayLength]]: value.[[ArrayLength]] }.
  - 16. Otherwise, if value has a [[MapData]] internal slot:
    - 16a. Set serialized to { [[Type]]: "Map", [[MapData]]: a new empty List }.
    - 16b. Set deep to true.
  - 17. Otherwise, if value has a [[SetData]] internal slot:
    - 17a. Set serialized to { [[Type]]: "Set", [[SetData]]: a new empty List }.
    - 17b. Set deep to true.
  - 18. Otherwise, if value has an [[ErrorData]] internal slot and value is not a platform object:
    - 18a. Let name be ? Get(value, "name").
    - 18b. If name is not one of "Error", "EvalError", "RangeError", "ReferenceError", "SyntaxError", "TypeError", or "URIError", then set name to "Error".
    - 18c. Let valueMessageDesc be ? value.[[GetOwnProperty]]("message").
    - 18d. Let message be undefined if IsDataDescriptor(valueMessageDesc) is false, and ? ToString(valueMessageDesc.[[Value]]) otherwise.
    - 18e. Let stack be an implementation-defined string that represents value.[[Stack]]. [JSERRORSTACKACCESSOR] [JSERRORSTACKS]
    - 18f. Set serialized to { [[Type]]: "Error", [[Name]]: name, [[Message]]: message, [[Stack]]: stack }.
    - 18g. User agents should attach a serialized representation of any interesting accompanying data which are not yet specified to serialized.
  - 19. Otherwise, if value is an Array exotic object:
    - 19a. Let valueLenDescriptor be ? OrdinaryGetOwnProperty(value, "length").
    - 19b. Let valueLen be valueLenDescriptor.[[Value]].
    - 19c. Set serialized to { [[Type]]: "Array", [[Length]]: valueLen, [[Properties]]: a new empty List }.
    - 19d. Set deep to true.
  - 20. Otherwise, if value is a platform object that is a serializable object:
    - 20a. If value has a [[Detached]] internal slot whose value is true, then throw a "DataCloneError" DOMException.
    - 20b. Let typeString be the identifier of the primary interface of value.
    - 20c. Set serialized to { [[Type]]: typeString }.
    - 20d. If value's primary interface is decorated with [SameAgentCluster], then set sameAgentCluster to true.
    - 20e. Set deep to true.
  - 21. Otherwise, if value is a platform object, then throw a "DataCloneError" DOMException.
  - 22. Otherwise, if IsCallable(value) is true, then throw a "DataCloneError" DOMException.
  - 23. Otherwise, if value has any internal slot other than [[Prototype]], [[Extensible]], or [[PrivateElements]], then throw a "DataCloneError" DOMException.
  - 24. Otherwise, if value is an exotic object and value is not the %Object.prototype% intrinsic object associated with any realm, then throw a "DataCloneError" DOMException.
  - 25. Otherwise:
    - 25a. Set serialized to { [[Type]]: "Object", [[Properties]]: a new empty List }.
    - 25b. Set deep to true.
  - 26. If sameAgentCluster is true, then restrict serialized to the same agent cluster; otherwise, set serialized.[[AgentCluster]] to null.
  - 27. Set memory[value] to serialized.
  - 28. If deep is true:
    - 28a. If value has a [[MapData]] internal slot:
      - 28a.i. Let copiedList be a new empty List.
      - 28a.ii. For each Record { [[Key]], [[Value]] } entry of value.[[MapData]]:
        - 28a.ii.A. Let copiedEntry be a new Record { [[Key]]: entry.[[Key]], [[Value]]: entry.[[Value]] }.
        - 28a.ii.B. If copiedEntry.[[Key]] is not the special value empty, append copiedEntry to copiedList.
      - 28a.iii. For each Record { [[Key]], [[Value]] } entry of copiedList:
        - 28a.iii.A. Let serializedKey be ? StructuredSerializeInternal(entry.[[Key]], forStorage, memory).
        - 28a.iii.B. Let serializedValue be ? StructuredSerializeInternal(entry.[[Value]], forStorage, memory).
        - 28a.iii.C. Append { [[Key]]: serializedKey, [[Value]]: serializedValue } to serialized.[[MapData]].
    - 28b. Otherwise, if value has a [[SetData]] internal slot:
      - 28b.i. Let copiedList be a new empty List.
      - 28b.ii. For each entry of value.[[SetData]]:
        - 28b.ii.A. If entry is not the special value empty, append entry to copiedList.
      - 28b.iii. For each entry of copiedList:
        - 28b.iii.A. Let serializedEntry be ? StructuredSerializeInternal(entry, forStorage, memory).
        - 28b.iii.B. Append serializedEntry to serialized.[[SetData]].
    - 28c. Otherwise, if value is a platform object that is a serializable object, then perform the serialization steps for value's primary interface, given value, serialized, and forStorage. The serialization steps may need to perform a sub-serialization. This is an operation which takes as input a value subValue, and returns StructuredSerializeInternal(subValue, forStorage, memory). (In other words, a sub…
    - 28d. Otherwise, for each key in ! EnumerableOwnProperties(value, key):
      - 28d.i. If ! HasOwnProperty(value, key) is true:
        - 28d.i.A. Let inputValue be ? value.[[Get]](key, value).
        - 28d.i.B. Let outputValue be ? StructuredSerializeInternal(inputValue, forStorage, memory).
        - 28d.i.C. Append { [[Key]]: key, [[Value]]: outputValue } to serialized.[[Properties]].
  - 29. If forStorage is true and serialized.[[AgentCluster]] is not null, then throw a "DataCloneError" DOMException.
  - 30. Return serialized.

#### [2.7.5 StructuredSerialize ( value )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserialize)

Status: n/a (no JavaScript values)

- [ ] [2.7.5 StructuredSerialize ( value )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserialize) — 2.7.5 StructuredSerialize ( value )
  - 1. Return ? StructuredSerializeInternal(value, false).

#### [2.7.6 StructuredSerializeForStorage ( value )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserializeforstorage)

Status: n/a (no JavaScript values)

- [ ] [2.7.6 StructuredSerializeForStorage ( value )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserializeforstorage) — 2.7.6 StructuredSerializeForStorage ( value )
  - 1. Return ? StructuredSerializeInternal(value, true).

#### [2.7.7 StructuredDeserialize ( serialized, targetRealm [ , memory ] )](https://html.spec.whatwg.org/multipage/structured-data.html#structureddeserialize)

Status: n/a (no JavaScript values)
<!-- definitions: sub-deserialization -->

- [ ] [2.7.7 StructuredDeserialize ( serialized, targetRealm [ , memory ] )](https://html.spec.whatwg.org/multipage/structured-data.html#structureddeserialize) — 2.7.7 StructuredDeserialize ( serialized, targetRealm [ , memory ] )
  - 1. If memory was not supplied, let memory be an empty map.
  - 2. If memory[serialized] exists, then return memory[serialized].
  - 3. If serialized.[[Type]] is "primitive", then return serialized.[[Value]].
  - 4. If serialized.[[AgentCluster]] is not null and targetRealm's corresponding agent cluster is not serialized.[[AgentCluster]], then throw a "DataCloneError" DOMException.
  - 5. Let deep be false.
  - 6. Let value be an uninitialized value.
  - 7. If serialized.[[Type]] is "Boolean", then set value to a new Boolean object in targetRealm whose [[BooleanData]] internal slot value is serialized.[[BooleanData]].
  - 8. Otherwise, if serialized.[[Type]] is "Number", then set value to a new Number object in targetRealm whose [[NumberData]] internal slot value is serialized.[[NumberData]].
  - 9. Otherwise, if serialized.[[Type]] is "BigInt", then set value to a new BigInt object in targetRealm whose [[BigIntData]] internal slot value is serialized.[[BigIntData]].
  - 10. Otherwise, if serialized.[[Type]] is "String", then set value to a new String object in targetRealm whose [[StringData]] internal slot value is serialized.[[StringData]].
  - 11. Otherwise, if serialized.[[Type]] is "Date", then set value to a new Date object in targetRealm whose [[DateValue]] internal slot value is serialized.[[DateValue]].
  - 12. Otherwise, if serialized.[[Type]] is "RegExp", then set value to a new RegExp object in targetRealm whose [[RegExpMatcher]] internal slot value is serialized.[[RegExpMatcher]], whose [[OriginalSource]] internal slot value is serialized.[[OriginalSource]], and whose [[OriginalFlags]] internal slot value is serialized.[[OriginalFlags]].
  - 13. Otherwise, if serialized.[[Type]] is "SharedArrayBuffer", then set value to a new SharedArrayBuffer object in targetRealm whose [[ArrayBufferData]] internal slot value is serialized.[[ArrayBufferData]] and whose [[ArrayBufferByteLength]] internal slot value is serialized.[[ArrayBufferByteLength]].
  - 14. Otherwise, if serialized.[[Type]] is "GrowableSharedArrayBuffer", then set value to a new SharedArrayBuffer object in targetRealm whose [[ArrayBufferData]] internal slot value is serialized.[[ArrayBufferData]], whose [[ArrayBufferByteLengthData]] internal slot value is serialized.[[ArrayBufferByteLengthData]], and whose [[ArrayBufferMaxByteLength]] internal slot value is serialized.[[ArrayBufferM…
  - 15. Otherwise, if serialized.[[Type]] is "ArrayBuffer", then set value to a new ArrayBuffer object in targetRealm whose [[ArrayBufferData]] internal slot value is serialized.[[ArrayBufferData]], and whose [[ArrayBufferByteLength]] internal slot value is serialized.[[ArrayBufferByteLength]]. If this throws an exception, catch it, and then throw a "DataCloneError" DOMException.
  - 16. Otherwise, if serialized.[[Type]] is "ResizableArrayBuffer", then set value to a new ArrayBuffer object in targetRealm whose [[ArrayBufferData]] internal slot value is serialized.[[ArrayBufferData]], whose [[ArrayBufferByteLength]] internal slot value is serialized.[[ArrayBufferByteLength]], and whose [[ArrayBufferMaxByteLength]] internal slot value is serialized.[[ArrayBufferMaxByteLength]]. If…
  - 17. Otherwise, if serialized.[[Type]] is "ArrayBufferView":
    - 17a. Let deserializedArrayBuffer be ? StructuredDeserialize(serialized.[[ArrayBufferSerialized]], targetRealm, memory).
    - 17b. If serialized.[[Constructor]] is "DataView", then set value to a new DataView object in targetRealm whose [[ViewedArrayBuffer]] internal slot value is deserializedArrayBuffer, whose [[ByteLength]] internal slot value is serialized.[[ByteLength]], and whose [[ByteOffset]] internal slot value is serialized.[[ByteOffset]].
    - 17c. Otherwise, set value to a new typed array object in targetRealm, using the constructor given by serialized.[[Constructor]], whose [[ViewedArrayBuffer]] internal slot value is deserializedArrayBuffer, whose [[TypedArrayName]] internal slot value is serialized.[[Constructor]], whose [[ByteLength]] internal slot value is serialized.[[ByteLength]], whose [[ByteOffset]] internal slot value is serializ…
  - 18. Otherwise, if serialized.[[Type]] is "Map":
    - 18a. Set value to a new Map object in targetRealm whose [[MapData]] internal slot value is a new empty List.
    - 18b. Set deep to true.
  - 19. Otherwise, if serialized.[[Type]] is "Set":
    - 19a. Set value to a new Set object in targetRealm whose [[SetData]] internal slot value is a new empty List.
    - 19b. Set deep to true.
  - 20. Otherwise, if serialized.[[Type]] is "Array":
    - 20a. Let outputProto be targetRealm.[[Intrinsics]].[[%Array.prototype%]].
    - 20b. Set value to ! ArrayCreate(serialized.[[Length]], outputProto).
    - 20c. Set deep to true.
  - 21. Otherwise, if serialized.[[Type]] is "Object":
    - 21a. Set value to a new Object in targetRealm.
    - 21b. Set deep to true.
  - 22. Otherwise, if serialized.[[Type]] is "Error":
    - 22a. Let prototype be %Error.prototype%.
    - 22b. If serialized.[[Name]] is "EvalError", then set prototype to %EvalError.prototype%.
    - 22c. If serialized.[[Name]] is "RangeError", then set prototype to %RangeError.prototype%.
    - 22d. If serialized.[[Name]] is "ReferenceError", then set prototype to %ReferenceError.prototype%.
    - 22e. If serialized.[[Name]] is "SyntaxError", then set prototype to %SyntaxError.prototype%.
    - 22f. If serialized.[[Name]] is "TypeError", then set prototype to %TypeError.prototype%.
    - 22g. If serialized.[[Name]] is "URIError", then set prototype to %URIError.prototype%.
    - 22h. Let message be serialized.[[Message]].
    - 22i. Set value to OrdinaryObjectCreate(prototype, « [[ErrorData]], [[Stack]] »).
    - 22j. Let messageDesc be PropertyDescriptor { [[Value]]: message, [[Writable]]: true, [[Enumerable]]: false, [[Configurable]]: true }.
    - 22k. If message is not undefined, then perform ! OrdinaryDefineOwnProperty(value, "message", messageDesc).
    - 22l. Set value.[[Stack]] to serialized.[[Stack]].
    - 22m. Any interesting accompanying data attached to serialized should be deserialized and attached to value.
  - 23. Otherwise:
    - 23a. Let interfaceName be serialized.[[Type]].
    - 23b. If the interface identified by interfaceName is not exposed in targetRealm, then throw a "DataCloneError" DOMException.
    - 23c. Set value to a new instance of the interface identified by interfaceName, created in targetRealm.
    - 23d. Set deep to true.
  - 24. Set memory[serialized] to value.
  - 25. If deep is true:
    - 25a. If serialized.[[Type]] is "Map":
      - 25a.i. For each Record { [[Key]], [[Value]] } entry of serialized.[[MapData]]:
        - 25a.i.A. Let deserializedKey be ? StructuredDeserialize(entry.[[Key]], targetRealm, memory).
        - 25a.i.B. Let deserializedValue be ? StructuredDeserialize(entry.[[Value]], targetRealm, memory).
        - 25a.i.C. Append { [[Key]]: deserializedKey, [[Value]]: deserializedValue } to value.[[MapData]].
    - 25b. Otherwise, if serialized.[[Type]] is "Set":
      - 25b.i. For each entry of serialized.[[SetData]]:
        - 25b.i.A. Let deserializedEntry be ? StructuredDeserialize(entry, targetRealm, memory).
        - 25b.i.B. Append deserializedEntry to value.[[SetData]].
    - 25c. Otherwise, if serialized.[[Type]] is "Array" or "Object":
      - 25c.i. For each Record { [[Key]], [[Value]] } entry of serialized.[[Properties]]:
        - 25c.i.A. Let deserializedValue be ? StructuredDeserialize(entry.[[Value]], targetRealm, memory).
        - 25c.i.B. Let result be ! CreateDataProperty(value, entry.[[Key]], deserializedValue).
        - 25c.i.C. Assert: result is true.
    - 25d. Otherwise:
      - 25d.i. Perform the appropriate deserialization steps for the interface identified by serialized.[[Type]], given serialized, value, and targetRealm. The deserialization steps may need to perform a sub-deserialization. This is an operation which takes as input a previously-serialized Record subSerialized, and returns StructuredDeserialize(subSerialized, targetRealm, memory). (In other words, a sub-deseria…
  - 26. Return value.

#### [2.7.8 StructuredSerializeWithTransfer ( value, transferList )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserializewithtransfer)

Status: n/a (no JavaScript values)

- [ ] [2.7.8 StructuredSerializeWithTransfer ( value, transferList )](https://html.spec.whatwg.org/multipage/structured-data.html#structuredserializewithtransfer) — 2.7.8 StructuredSerializeWithTransfer ( value, transferList )
  - 1. Let memory be an empty map.
  - 2. For each transferable of transferList:
    - 2a. If transferable has neither an [[ArrayBufferData]] internal slot nor a [[Detached]] internal slot, then throw a "DataCloneError" DOMException.
    - 2b. If transferable has an [[ArrayBufferData]] internal slot and IsSharedArrayBuffer(transferable) is true, then throw a "DataCloneError" DOMException.
    - 2c. If memory[transferable] exists, then throw a "DataCloneError" DOMException.
    - 2d. Set memory[transferable] to { [[Type]]: an uninitialized value, [[AgentCluster]]: null }.
  - 3. Let serialized be ? StructuredSerializeInternal(value, false, memory).
  - 4. Let transferDataHolders be a new empty List.
  - 5. For each transferable of transferList:
    - 5a. If transferable has an [[ArrayBufferData]] internal slot and IsDetachedBuffer(transferable) is true, then throw a "DataCloneError" DOMException.
    - 5b. If transferable has a [[Detached]] internal slot and transferable.[[Detached]] is true, then throw a "DataCloneError" DOMException.
    - 5c. Let dataHolder be memory[transferable].
    - 5d. If transferable has an [[ArrayBufferData]] internal slot:
      - 5d.i. If transferable has an [[ArrayBufferMaxByteLength]] internal slot:
        - 5d.i.A. Set dataHolder.[[Type]] to "ResizableArrayBuffer".
        - 5d.i.B. Set dataHolder.[[ArrayBufferData]] to transferable.[[ArrayBufferData]].
        - 5d.i.C. Set dataHolder.[[ArrayBufferByteLength]] to transferable.[[ArrayBufferByteLength]].
        - 5d.i.D. Set dataHolder.[[ArrayBufferMaxByteLength]] to transferable.[[ArrayBufferMaxByteLength]].
      - 5d.ii. Otherwise:
        - 5d.ii.A. Set dataHolder.[[Type]] to "ArrayBuffer".
        - 5d.ii.B. Set dataHolder.[[ArrayBufferData]] to transferable.[[ArrayBufferData]].
        - 5d.ii.C. Set dataHolder.[[ArrayBufferByteLength]] to transferable.[[ArrayBufferByteLength]].
      - 5d.iii. Perform ? DetachArrayBuffer(transferable).
    - 5e. Otherwise:
      - 5e.i. Assert: transferable is a platform object that is a transferable object.
      - 5e.ii. Let interfaceName be the identifier of the primary interface of transferable.
      - 5e.iii. Set dataHolder.[[Type]] to interfaceName.
      - 5e.iv. If transferable's primary interface is decorated with [SameAgentCluster], then restrict dataHolder to the same agent cluster.
      - 5e.v. Perform the appropriate transfer steps for the interface identified by interfaceName, given transferable and dataHolder.
      - 5e.vi. Set transferable.[[Detached]] to true.
    - 5f. Append dataHolder to transferDataHolders.
  - 6. Let result be { [[Serialized]]: serialized, [[TransferDataHolders]]: transferDataHolders, [[InterfaceNames]]: an empty ordered set, [[AgentCluster]]: null }.
  - 7. For each object → record of memory:
    - 7a. If object is a platform object, then append record.[[Type]] to result.[[InterfaceNames]].
    - 7b. If record.[[AgentCluster]] is not null, then restrict result to the same agent cluster.
  - 8. Return result.

#### [2.7.9 StructuredDeserializeWithTransfer ( serializeWithTransferResult, targetRealm )](https://html.spec.whatwg.org/multipage/structured-data.html#structureddeserializewithtransfer)

Status: n/a (no JavaScript values)

- [ ] [2.7.9 StructuredDeserializeWithTransfer ( serializeWithTransferResult, targetRealm )](https://html.spec.whatwg.org/multipage/structured-data.html#structureddeserializewithtransfer) — 2.7.9 StructuredDeserializeWithTransfer ( serializeWithTransferResult, targetRealm )
  - 1. Let memory be an empty map.
  - 2. If serializeWithTransferResult.[[AgentCluster]] is not null and targetRealm's corresponding agent cluster is not serializeWithTransferResult.[[AgentCluster]], then throw a "DataCloneError" DOMException.
  - 3. For each interfaceName of serializeWithTransferResult.[[InterfaceNames]]:
    - 3a. If the interface identified by interfaceName is not exposed in targetRealm, then throw a "DataCloneError" DOMException.
  - 4. Let transferredValues be a new empty List.
  - 5. For each transferDataHolder of serializeWithTransferResult.[[TransferDataHolders]]:
    - 5a. Let value be an uninitialized value.
    - 5b. If transferDataHolder.[[Type]] is "ArrayBuffer", then set value to a new ArrayBuffer object in targetRealm whose [[ArrayBufferData]] internal slot value is transferDataHolder.[[ArrayBufferData]], and whose [[ArrayBufferByteLength]] internal slot value is transferDataHolder.[[ArrayBufferByteLength]].
    - 5c. Otherwise, if transferDataHolder.[[Type]] is "ResizableArrayBuffer", then set value to a new ArrayBuffer object in targetRealm whose [[ArrayBufferData]] internal slot value is transferDataHolder.[[ArrayBufferData]], whose [[ArrayBufferByteLength]] internal slot value is transferDataHolder.[[ArrayBufferByteLength]], and whose [[ArrayBufferMaxByteLength]] internal slot value is transferDataHolder.[…
    - 5d. Otherwise:
      - 5d.i. Let interfaceName be transferDataHolder.[[Type]].
      - 5d.ii. Set value to a new instance of the interface identified by interfaceName, created in targetRealm.
      - 5d.iii. Perform the appropriate transfer-receiving steps for the interface identified by interfaceName given transferDataHolder and value.
    - 5e. Set memory[transferDataHolder] to value.
    - 5f. Append value to transferredValues.
  - 6. Let deserialized be ? StructuredDeserialize(serializeWithTransferResult.[[Serialized]], targetRealm, memory).
  - 7. Return { [[Deserialized]]: deserialized, [[TransferredValues]]: transferredValues }.

#### [2.7.10 Performing serialization and transferring from other specifications](https://html.spec.whatwg.org/multipage/structured-data.html#performing-structured-clones-from-other-specifications)

Status: n/a (no JavaScript values)

#### [2.7.11 Structured cloning API](https://html.spec.whatwg.org/multipage/structured-data.html#structured-cloning)

Status: n/a (no structured serialization, and no use for cloning host values)

- [x] [WindowOrWorkerGlobalScope.structuredClone(value, options)](https://html.spec.whatwg.org/multipage/structured-data.html#dom-structuredclone) — The structuredClone(value, options) method steps are:
  - 1. Let serialized be ? StructuredSerializeWithTransfer(value, options["transfer"]).
  - 2. Let deserializeRecord be ? StructuredDeserializeWithTransfer(serialized, this's relevant realm).
  - 3. Return deserializeRecord.[[Deserialized]].
