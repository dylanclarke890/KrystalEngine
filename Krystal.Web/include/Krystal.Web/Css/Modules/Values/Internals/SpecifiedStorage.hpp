#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueNumber.hpp"
#include <cstddef>
#include <new>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  struct ComputedStyleDependencies;
  struct SerialisationContext;
  struct SpecifiedOperations;

  enum class PropertyId : uint16;
  enum class ValueId : uint16;

  /// @brief How a declaration stores a value of its property's specified type in its payload: the value
  /// itself if it fits, or a reference to a box that the declaration's copies share.
  struct SpecifiedStorage
  {
    /// @brief The size and alignment of a payload: a number and its unit, or a pointer and a tag.
    constexpr static size_t PayloadSize = 16uz;
    constexpr static size_t PayloadAlignment = 8uz;

    /// @brief Whether a @p T is held in place. One that can't be copied is boxed whatever its size.
    template <typename T>
    constexpr static bool IsInline =
      sizeof(T) <= PayloadSize && alignof(T) <= PayloadAlignment && CopyConstructible<T>;

    template <typename T>
    struct Box final : RefCounted<Box<T>>
    {
      const T Value;

      explicit Box(T &&value) noexcept : Value(krys::move(value))
      {
      }
    };

    /// @brief The object in the payload of a declaration of a @p T.
    template <typename T>
    using Stored = conditional_t<IsInline<T>, T, Ref<const Box<T>>>;

    /// @brief Stores @p value in @p payload, which holds nothing.
    template <typename T>
    static void Construct(std::byte *payload, T value) noexcept
    {
      static_assert(sizeof(Stored<T>) <= PayloadSize && alignof(Stored<T>) <= PayloadAlignment);
      if constexpr (IsInline<T>)
      {
        new (static_cast<void *>(payload)) T(krys::move(value));
      }
      else
      {
        new (static_cast<void *>(payload)) Stored<T>(AdoptRef(*new Box<T>(krys::move(value))));
      }
    }

    template <typename T>
    KRYS_NODISCARD static Stored<T> &StoredIn(std::byte *payload) noexcept
    {
      return *std::launder(reinterpret_cast<Stored<T> *>(payload));
    }

    template <typename T>
    KRYS_NODISCARD static const Stored<T> &StoredIn(const std::byte *payload) noexcept
    {
      return *std::launder(reinterpret_cast<const Stored<T> *>(payload));
    }

    template <typename T>
    KRYS_NODISCARD static const T &Get(const std::byte *payload) noexcept
    {
      if constexpr (IsInline<T>)
      {
        return StoredIn<T>(payload);
      }
      else
      {
        return StoredIn<T>(payload)->Value;
      }
    }
  };

  /// @brief What a declaration does with a value of its property's specified type, which it finds from the
  /// property's id. The functions are given the payloads of declarations of the type.
  struct SpecifiedOperations
  {
    /// @brief Whether declarations hold the type in a shared box rather than in place.
    bool IsBoxed;

    // These are null if copying the bytes, or doing nothing, is enough.

    /// @brief Copies the second payload's value into the first, which holds nothing.
    void (*Copy)(std::byte *, const std::byte *) noexcept;
    /// @brief Moves the second payload's value into the first, which holds nothing, leaving the second so.
    void (*Relocate)(std::byte *, std::byte *) noexcept;
    void (*Destroy)(std::byte *) noexcept;

    CSSOMString (*CssText)(const std::byte *, const SerialisationContext &) noexcept;
    bool (*Equals)(const std::byte *, const std::byte *) noexcept;
    ValueId (*Keyword)(const std::byte *) noexcept;
    Maybe<ValueNumber> (*Number)(const std::byte *) noexcept;
    bool (*MayDependOnBaseUrl)(const std::byte *) noexcept;
    bool (*TraverseSubresources)(const std::byte *, const Func<bool(const CachedResource &)> &) noexcept;
    void (*CollectComputedStyleDependencies)(const std::byte *, ComputedStyleDependencies &) noexcept;

    // The rest are null unless the type is a list that is read an item at a time.

    size_t (*ItemCount)(const std::byte *) noexcept;
    /// @brief Stores a list of one of the second payload's items in the first, which holds nothing.
    void (*ConstructItem)(std::byte *, const std::byte *, size_t) noexcept;
    /// @brief Stores a list of the items of the last two payloads in the first, which holds nothing.
    void (*ConstructJoined)(std::byte *, const std::byte *, const std::byte *) noexcept;
  };

  /// @brief The operations of a specified type. A property's type is instantiated once, in the source file
  /// its header goes with; the members are defined in `SpecifiedType.hpp`.
  template <typename T>
  struct SpecifiedType
  {
    static const SpecifiedOperations Operations;

  private:
    KRYS_NODISCARD static const T &Of(const std::byte *payload) noexcept
    {
      return SpecifiedStorage::Get<T>(payload);
    }

    static void Copy(std::byte *payload, const std::byte *from) noexcept;

    static void Relocate(std::byte *payload, std::byte *from) noexcept;

    static void Destroy(std::byte *payload) noexcept;

    KRYS_NODISCARD static CSSOMString CssText(const std::byte *payload,
                                              const SerialisationContext &context) noexcept;

    KRYS_NODISCARD static bool Equals(const std::byte *a, const std::byte *b) noexcept;

    KRYS_NODISCARD static ValueId Keyword(const std::byte *payload) noexcept;

    KRYS_NODISCARD static Maybe<ValueNumber> Number(const std::byte *payload) noexcept;

    KRYS_NODISCARD static bool MayDependOnBaseUrl(const std::byte *payload) noexcept;

    KRYS_NODISCARD static bool
      TraverseSubresources(const std::byte *payload,
                           const Func<bool(const CachedResource &)> &handler) noexcept;

    static void CollectComputedStyleDependencies(const std::byte *payload,
                                                 ComputedStyleDependencies &dependencies) noexcept;
  };

  /// @brief The operations of longhand @p id's specified type. Defined in the generated
  /// `PropertySpecified.cpp`.
  /// @pre @p id is a longhand or `PropertyId::Custom`.
  KRYS_NODISCARD const SpecifiedOperations &OperationsOfProperty(PropertyId id) noexcept;
}
