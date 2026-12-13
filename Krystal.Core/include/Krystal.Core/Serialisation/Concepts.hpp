#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Serialisation/Access.hpp"
#include "Krystal.Core/Serialisation/Builtins.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/TypeTraits.hpp"

namespace krys::serialisation
{
#pragma region Archive Type Concepts

  /// @brief A type that needs to be supported by all archives by default.
  template <typename T>
  concept ArchiveBuiltin =
    Number<remove_cvref_t<T>> || SameAsAnyOf<remove_cvref_t<T>, byte, char, uchar, short, ushort, string>;

  /// @brief A special type that provides a name for the next field to be serialised along with its
  /// value.
  template <typename T>
  concept ArchiveNamedField = DerivedFrom<remove_cvref_t<T>, detail::NamedField>;

  /// @brief A special type that indicates a container is about to be serialised, and provides its size.
  template <typename T>
  concept ArchiveContainerSize = DerivedFrom<remove_cvref_t<T>, detail::ContainerSize>;

  /// @brief A special type that indicates a key-value pair is being serialised.
  template <typename T>
  concept ArchiveKeyValuePair = DerivedFrom<remove_cvref_t<T>, detail::KeyValuePair>;

  /// @brief A type that requires custom serialisation methods.
  template <typename T>
  concept ArchiveCustom =
    !ArchiveBuiltin<T> && !ArchiveNamedField<T> && !ArchiveContainerSize<T> && !ArchiveKeyValuePair<T>;

  template <typename T>
  concept ArchiveVersion = SameType<remove_cvref_t<T>, Version>;

#pragma endregion

#pragma region Serialisation Method Concepts

  template <typename Archive, typename T>
  concept HasVersionedTransferMember = requires(Archive &archive, remove_cvref_t<T> &value) {
    Access::MemberTransfer(archive, value, Version {0});
  };

  template <typename Archive, typename T>
  concept HasVersionedSaveMember = requires(Archive &archive, const remove_cvref_t<T> &value) {
    Access::MemberSave(archive, value, Version {0});
  };

  template <typename Archive, typename T>
  concept HasVersionedLoadMember =
    requires(Archive &archive, remove_cvref_t<T> &value) { Access::MemberLoad(archive, value, Version {0}); };

  template <typename Archive, typename T>
  concept HasVersionedTransferNonMember = requires(Archive &archive, remove_cvref_t<T> &value) {
    Access::NonMemberTransfer(archive, value, Version {0});
  };

  template <typename Archive, typename T>
  concept HasVersionedSaveNonMember = requires(Archive &archive, const remove_cvref_t<T> &value) {
    Access::NonMemberSave(archive, value, Version {0});
  };

  template <typename Archive, typename T>
  concept HasVersionedLoadNonMember = requires(Archive &archive, remove_cvref_t<T> &value) {
    Access::NonMemberLoad(archive, value, Version {0});
  };

  template <typename Archive, typename T>
  concept HasNonVersionedTransferMember =
    requires(Archive &archive, remove_cvref_t<T> &value) { Access::MemberTransfer(archive, value); };

  template <typename Archive, typename T>
  concept HasNonVersionedSaveMember =
    requires(Archive &archive, const remove_cvref_t<T> &value) { Access::MemberSave(archive, value); };

  template <typename Archive, typename T>
  concept HasNonVersionedLoadMember =
    requires(Archive &archive, remove_cvref_t<T> &value) { Access::MemberLoad(archive, value); };

  template <typename Archive, typename T>
  concept HasNonVersionedTransferNonMember =
    requires(Archive &archive, remove_cvref_t<T> &value) { Access::NonMemberTransfer(archive, value); };

  template <typename Archive, typename T>
  concept HasNonVersionedSaveNonMember =
    requires(Archive &archive, const remove_cvref_t<T> &value) { Access::NonMemberSave(archive, value); };

  template <typename Archive, typename T>
  concept HasNonVersionedLoadNonMember =
    requires(Archive &archive, remove_cvref_t<T> &value) { Access::NonMemberLoad(archive, value); };

#pragma endregion

#pragma region Archive Traits

  template <typename T>
  struct ArchiveTraits
  {
    constexpr static bool IsWriter = false;
    constexpr static bool IsReader = false;
    constexpr static bool IsBinary = false;
    constexpr static bool IsText = false;
  };

  template <typename Archive>
  concept IsArchiveWriter = ArchiveTraits<remove_cvref_t<Archive>>::IsWriter;

  template <typename Archive>
  concept IsArchiveReader = ArchiveTraits<remove_cvref_t<Archive>>::IsReader;

  template <typename Archive>
  concept IsArchive = IsArchiveWriter<remove_cvref_t<Archive>> || IsArchiveReader<remove_cvref_t<Archive>>;

  template <typename Archive>
  concept IsBinaryArchive = ArchiveTraits<remove_cvref_t<Archive>>::IsBinary;

  template <typename Archive>
  concept IsTextArchive = ArchiveTraits<remove_cvref_t<Archive>>::IsText;

#pragma endregion
}
