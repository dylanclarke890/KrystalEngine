#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueNumber.hpp"
#include <cstddef>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  struct ComputedStyleDependencies;

  enum class PropertyId : uint16;
  enum class ValueId : uint16;

  /// @brief What a declaration does with a value of its property's specified type, which it finds from the
  /// property's id. The functions are given the payloads of declarations of the type.
  struct PropertyValueVTable
  {
    /// @brief The address of the type's `PropertyValueTag`.
    const std::byte *Type;

    /// @brief Whether declarations hold the type in a shared box rather than in place.
    bool IsBoxed;

    // These are null if copying the bytes, or doing nothing, is enough.

    /// @brief Copies the second payload's value into the first, which holds nothing.
    void (*Copy)(std::byte *, const std::byte *) noexcept;
    /// @brief Moves the second payload's value into the first, which holds nothing, leaving the second so.
    void (*Relocate)(std::byte *, std::byte *) noexcept;
    void (*Destroy)(std::byte *) noexcept;

    CSSOMString (*CssText)(const std::byte *) noexcept;
    bool (*Equals)(const std::byte *, const std::byte *) noexcept;
    ValueId (*Keyword)(const std::byte *) noexcept;
    Maybe<ValueNumber> (*Number)(const std::byte *) noexcept;
    bool (*MayDependOnBaseUrl)(const std::byte *) noexcept;
    bool (*TraverseSubresources)(const std::byte *, const Func<bool(const CachedResource &)> &) noexcept;
    void (*CollectDependencies)(const std::byte *, ComputedStyleDependencies &) noexcept;

    // The rest are null unless the type is a list that is read an item at a time.

    size_t (*ItemCount)(const std::byte *) noexcept;
    /// @brief Stores a list of one of the second payload's items in the first, which holds nothing.
    void (*ConstructItem)(std::byte *, const std::byte *, size_t) noexcept;
    /// @brief Stores a list of the items of the last two payloads in the first, which holds nothing.
    void (*ConstructJoined)(std::byte *, const std::byte *, const std::byte *) noexcept;
  };

  /// @brief A byte for each specified type, whose address stands for the type.
  /// @note It isn't const, so that the linker can't merge the bytes of different types.
  template <typename T>
  inline std::byte PropertyValueTag {};

  /// @brief The functions for longhand @p id's specified type. Defined in the generated
  /// `PropertySpecified.cpp`, the only file that makes the tables.
  /// @pre @p id is a longhand or `PropertyId::Custom`.
  KRYS_NODISCARD const PropertyValueVTable &VTableOfProperty(PropertyId id) noexcept;

  /// @brief Whether @p T is longhand @p id's specified type.
  /// @pre @p id is a longhand or `PropertyId::Custom`.
  template <typename T>
  KRYS_NODISCARD bool IsSpecifiedTypeOf(PropertyId id) noexcept
  {
    return VTableOfProperty(id).Type == &PropertyValueTag<T>;
  }
}
