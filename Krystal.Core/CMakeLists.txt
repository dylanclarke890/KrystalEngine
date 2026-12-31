add_library(Krystal.Core STATIC)

target_link_libraries(Krystal.Core 
  PUBLIC
    llvm
    unordered_dense::unordered_dense

  PRIVATE
    RapidJSON rapidjson
    spdlog::spdlog
    # we don't link RapidXML as a library since it's header-only
)

set_target_properties(Krystal.Core
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
	  CXX_EXTENSIONS OFF
	  COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Core
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Core
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

# Third-party - unordered_dense (header-only; public, since HashMap and HashSet are built on it)
find_package(unordered_dense CONFIG REQUIRED)

# Third-party - tuplet (header-only; public, since AggregateTuple is built on it). Without
# [[msvc::no_unique_address]]: MSVC corrupts a variant that shares its address with an empty element.
find_package(tuplet CONFIG REQUIRED)
target_link_libraries(Krystal.Core PUBLIC tuplet::tuplet)
target_compile_definitions(Krystal.Core PUBLIC TUPLET_NO_UNIQUE_ADDRESS=0)

# Third-party - RapidJSON
find_package(RapidJSON CONFIG REQUIRED)

# Third-party - spdlog
find_package(spdlog CONFIG REQUIRED)

# Third-party - RapidXML
find_path(RAPIDXML_INCLUDE_DIRS "rapidxml/rapidxml.hpp")
target_include_directories(Krystal.Core PRIVATE ${RAPIDXML_INCLUDE_DIRS})

# Third-party - rapidhash (header-only; public, since the hashers inline it)
find_path(RAPIDHASH_INCLUDE_DIRS "rapidhash.h" REQUIRED)
target_include_directories(Krystal.Core PUBLIC ${RAPIDHASH_INCLUDE_DIRS})

target_precompile_headers(Krystal.Core PRIVATE
  <chrono>
  <concepts>
  <format>
  <functional>
  <memory>
  <optional>
  <span>
  <string>
  <string_view>
  <tuple>
  <type_traits>
  <utility>
  <vector>
  "include/Krystal.Core/Memory/IntrusivePtr.hpp"
)

target_sources(Krystal.Core
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      # Top-level headers
      include/Krystal.Core/Assert.hpp
      include/Krystal.Core/Atomics.hpp
      include/Krystal.Core/Attributes.hpp
      include/Krystal.Core/Concepts.hpp
      include/Krystal.Core/Debug.hpp
      include/Krystal.Core/Endian.hpp
      include/Krystal.Core/Enum.hpp
      include/Krystal.Core/Hashing/FastHash.hpp
      include/Krystal.Core/Hashing/HashAlgorithm.hpp
      include/Krystal.Core/Hashing/StableHash.hpp
      include/Krystal.Core/Macros.hpp
      include/Krystal.Core/Move.hpp
      include/Krystal.Core/Numeric.hpp
      include/Krystal.Core/TriState.hpp
      include/Krystal.Core/TypeCast.hpp
      include/Krystal.Core/TypeTraits.hpp
      include/Krystal.Core/Visitor.hpp

      # Containers
      include/Krystal.Core/Containers/Array.hpp
      include/Krystal.Core/Containers/BloomFilter.hpp
      include/Krystal.Core/Containers/EnumSet.hpp
      include/Krystal.Core/Containers/FixedList.hpp
      include/Krystal.Core/Containers/HashMap.hpp
      include/Krystal.Core/Containers/HashSet.hpp
      include/Krystal.Core/Containers/IntervalTree.hpp
      include/Krystal.Core/Containers/List.hpp
      include/Krystal.Core/Containers/ListHashSet.hpp
      include/Krystal.Core/Containers/Queue.hpp
      include/Krystal.Core/Containers/RedBlackTree.hpp
      include/Krystal.Core/Containers/RefCountedFixedList.hpp
      include/Krystal.Core/Containers/SharedList.hpp
      include/Krystal.Core/Containers/SmallHashMap.hpp
      include/Krystal.Core/Containers/SmallList.hpp
      include/Krystal.Core/Containers/Span.hpp
      include/Krystal.Core/Containers/Stack.hpp
      include/Krystal.Core/Containers/TinyLRUCache.hpp
      include/Krystal.Core/Containers/WeakSet.hpp

      # Detection
      include/Krystal.Core/Detection/AddressSpaceBitSize.hpp
      include/Krystal.Core/Detection/Compiler.hpp
      include/Krystal.Core/Detection/CPU.hpp
      include/Krystal.Core/Detection/OS.hpp

      # IO
      include/Krystal.Core/IO/Backends/NativeFileBackend.hpp
      include/Krystal.Core/IO/Streams/MemoryStream.hpp
      include/Krystal.Core/IO/Streams/NativeFileStream.hpp
      include/Krystal.Core/IO/Streams/Stream.hpp
      include/Krystal.Core/IO/Streams/StreamUtils.hpp
      include/Krystal.Core/IO/Common.hpp
      include/Krystal.Core/IO/IFileBackend.hpp
      include/Krystal.Core/IO/Path.hpp
      include/Krystal.Core/IO/VirtualFileSystem.hpp
      
      # Log
      include/Krystal.Core/Log/ILogger.hpp

      # Memory
      include/Krystal.Core/Memory/AlignedStorage.hpp
      include/Krystal.Core/Memory/AllowCompactPointers.hpp
      include/Krystal.Core/Memory/CanMakeCheckedPtr.hpp
      include/Krystal.Core/Memory/CanMakeWeakPtr.hpp
      include/Krystal.Core/Memory/CheckedPtr.hpp
      include/Krystal.Core/Memory/CompactPtrTuple.hpp
      include/Krystal.Core/Memory/CompactRefPtrTuple.hpp
      include/Krystal.Core/Memory/CompactUniquePtrTuple.hpp
      include/Krystal.Core/Memory/DataRef.hpp
      include/Krystal.Core/Memory/ForbidHeapAllocation.hpp
      include/Krystal.Core/Memory/InlineWeakPtr.hpp
      include/Krystal.Core/Memory/IntrusivePtr.hpp
      include/Krystal.Core/Memory/NeverDestroyed.hpp
      include/Krystal.Core/Memory/Packed.hpp
      include/Krystal.Core/Memory/PointerComparison.hpp
      include/Krystal.Core/Memory/RefCounted.hpp
      include/Krystal.Core/Memory/RefPtr.hpp
      include/Krystal.Core/Memory/TaggedPtr.hpp
      include/Krystal.Core/Memory/ThreadSafeWeakPtr.hpp
      include/Krystal.Core/Memory/UnalignedAccess.hpp
      include/Krystal.Core/Memory/UniqueArray.hpp
      include/Krystal.Core/Memory/UniquePtr.hpp
      include/Krystal.Core/Memory/WeakPtr.hpp
      include/Krystal.Core/Memory/WeakPtrFactory.hpp
      include/Krystal.Core/Memory/WeakPtrImpl.hpp

      # Serialisation
      include/Krystal.Core/Serialisation/Access.hpp
      include/Krystal.Core/Serialisation/Builtins.hpp
      include/Krystal.Core/Serialisation/Concepts.hpp
      include/Krystal.Core/Serialisation/Archives/Adapters/RapidJsonStreamAdapters.hpp
      include/Krystal.Core/Serialisation/Archives/BaseArchive.hpp
      include/Krystal.Core/Serialisation/Archives/BinaryArchive.hpp
      include/Krystal.Core/Serialisation/Archives/JsonArchive.hpp
      include/Krystal.Core/Serialisation/Archives/XmlArchive.hpp
      include/Krystal.Core/Serialisation/Types/Generic/KeyValuePairContainer.hpp
      include/Krystal.Core/Serialisation/Types/Array.hpp
      include/Krystal.Core/Serialisation/Types/HashMap.hpp
      include/Krystal.Core/Serialisation/Types/List.hpp
      include/Krystal.Core/Serialisation/Types/Pair.hpp

      # Strings
      include/Krystal.Core/Strings/ASCII.hpp
      include/Krystal.Core/Strings/CodePointIterator.hpp
      include/Krystal.Core/Strings/HexNumber.hpp
      include/Krystal.Core/Strings/NumberFormatting.hpp
      include/Krystal.Core/Strings/ParsingUtilities.hpp
      include/Krystal.Core/Strings/String.hpp
      include/Krystal.Core/Strings/StringAtom.hpp
      include/Krystal.Core/Strings/StringBuilder.hpp
      include/Krystal.Core/Strings/StringToIntegerConversion.hpp
      include/Krystal.Core/Strings/TextStream.hpp
      include/Krystal.Core/Strings/Unicode.hpp

      # Threading
      include/Krystal.Core/Threading/CancellationToken.hpp
      include/Krystal.Core/Threading/JobSequence.hpp
      include/Krystal.Core/Threading/JobSystem.hpp
      include/Krystal.Core/Threading/MainThread.hpp
      include/Krystal.Core/Threading/ManualWorkQueue.hpp
      include/Krystal.Core/Threading/TaskInbox.hpp
      include/Krystal.Core/Threading/Thread.hpp
      include/Krystal.Core/Threading/WorkQueue.hpp

      # Time
      include/Krystal.Core/Time/Duration.hpp
      include/Krystal.Core/Time/MonotonicTime.hpp
      include/Krystal.Core/Time/ThreadTimers.hpp
      include/Krystal.Core/Time/Timer.hpp

      # Types
      include/Krystal.Core/Types/AggregateTuple.hpp
      include/Krystal.Core/Types/BoolOr.hpp
      include/Krystal.Core/Types/CompactVariant.hpp
      include/Krystal.Core/Types/Decimal.hpp
      include/Krystal.Core/Types/Expected.hpp
      include/Krystal.Core/Types/Func.hpp
      include/Krystal.Core/Types/IterationStatus.hpp
      include/Krystal.Core/Types/Markable.hpp
      include/Krystal.Core/Types/Maybe.hpp
      include/Krystal.Core/Types/NTTPMaybe.hpp
      include/Krystal.Core/Types/Null.hpp
      include/Krystal.Core/Types/NTTPString.hpp
      include/Krystal.Core/Types/Pair.hpp
      include/Krystal.Core/Types/SharedBuffer.hpp
      include/Krystal.Core/Types/Tuple.hpp
      include/Krystal.Core/Types/TypeList.hpp
      include/Krystal.Core/Types/Variant.hpp

      # Utils
      include/Krystal.Core/Utils/Apply.hpp
      include/Krystal.Core/Utils/ByteUtils.hpp
      include/Krystal.Core/Utils/IsEOF.hpp
      include/Krystal.Core/Utils/NestingLevelIncrementer.hpp
      include/Krystal.Core/Utils/NativeHandle.hpp
      include/Krystal.Core/Utils/ScopeExit.hpp
      include/Krystal.Core/Utils/ScopedProfiler.hpp
      include/Krystal.Core/Utils/SetForScope.hpp
      include/Krystal.Core/Utils/SourceLocation.hpp
      include/Krystal.Core/Utils/StringId.hpp
      include/Krystal.Core/Utils/StrongOrder.hpp
      include/Krystal.Core/Utils/Tags.hpp

  PRIVATE
    # Detection
    
    # IO
    src/IO/Backends/NativeFileBackend.cpp
    src/IO/Streams/NativeFileStream.cpp
    src/IO/Path.cpp
    src/IO/VirtualFileSystem.cpp
    
    # Log
    src/Log/SpdlogLogger.cpp
    
    # Threading
    src/Threading/JobSequence.cpp
    src/Threading/JobSystem.cpp
    src/Threading/MainThread.cpp
    src/Threading/ManualWorkQueue.cpp
    src/Threading/TaskInbox.cpp
    src/Threading/Thread.cpp

    # Time
    src/Time/ThreadTimers.cpp
    src/Time/Timer.cpp

    # Types
    src/Types/Decimal.cpp
    src/Types/SharedBuffer.cpp

    # Utils
    src/Utils/ScopedProfiler.cpp

    # Strings
    src/Strings/NumberFormatting.cpp
    src/Strings/StringBuilder.cpp
    src/Strings/TextStream.cpp
)
