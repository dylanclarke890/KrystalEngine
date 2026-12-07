#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/ValueNumber.hpp"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <memory>
#include <new>
#include <tuple>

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

  namespace detail
  {
    /// @brief A primitive numeric value, which only holds its data.
    template <typename T>
    concept HasUsedSizeOfData = requires {
      { T::Data::UsedSize } -> ConvertibleTo<size_t>;
    } && sizeof(T) == sizeof(typename T::Data);

    /// @brief A wrapper of one value.
    template <typename T>
    concept WrapsOneElement = !HasUsedSizeOfData<T> && requires {
      { std::tuple_size<T>::value } -> ConvertibleTo<size_t>;
    } && std::tuple_size<T>::value == 1uz && sizeof(T) == sizeof(std::tuple_element_t<0uz, T>);

    /// @brief How many of a type's bytes hold its value, leaving out its tail padding.
    template <typename T>
    struct UsedSize
    {
      constexpr static size_t Value = sizeof(T);
    };

    template <HasUsedSizeOfData T>
    struct UsedSize<T>
    {
      constexpr static size_t Value = T::Data::UsedSize;
    };

    template <WrapsOneElement T>
    struct UsedSize<T>
    {
      constexpr static size_t Value = UsedSize<remove_cvref_t<std::tuple_element_t<0uz, T>>>::Value;
    };

    /// @brief A variant's one-byte tag follows its largest alternative.
    template <typename... Ts>
    struct UsedSize<Variant<Ts...>>
    {
      constexpr static size_t Value = []
      {
        constexpr auto alignment = std::max({alignof(Ts)...});
        constexpr auto roundUp = [](size_t size)
        {
          return (size + alignment - 1uz) / alignment * alignment;
        };
        constexpr auto used = roundUp(std::max({sizeof(Ts)...})) + 1uz;
        // No padding is assumed of a variant that is laid out some other way.
        return sizeof(Variant<Ts...>) == roundUp(used) ? used : sizeof(Variant<Ts...>);
      }();
    };
  }

  /// @brief How a declaration stores a value of its property's specified type in its payload: in place if
  /// it's small enough, or as a pointer to a box that the declaration's copies share.
  struct SpecifiedStorage
  {
    /// @brief The most a value held in place can use: a number and the tag that gives its unit.
    constexpr static size_t InlineSize = 9uz;

    /// @brief Whether a @p T is held in place. Such values are moved by copying their bytes. One that can't
    /// be copied is boxed whatever its size, as a declaration's copies share the box.
    template <typename T>
    constexpr static bool IsInline =
      detail::UsedSize<T>::Value <= InlineSize && alignof(T) <= 8uz && CopyConstructible<T>;

    struct BoxHeader
    {
      mutable uint32 RefCount {1u};
    };

    /// @brief Where a box's value is, whatever its type.
    constexpr static size_t BoxValueOffset = 8uz;

    template <typename T>
    struct Box final : BoxHeader
    {
      // Without this, a value of a lesser alignment would be in the header's padding.
      alignas(BoxValueOffset) T Value;

      explicit Box(T &&value) noexcept : Value(krys::move(value))
      {
      }
    };

    /// @brief Stores @p value in @p payload, which holds nothing.
    template <typename T>
    static void Construct(std::byte *payload, T value) noexcept
    {
      if constexpr (IsInline<T>)
      {
        // Only the bytes used are written: the rest of the declaration is in the padding.
        alignas(T) std::byte bytes[sizeof(T)];
        new (static_cast<void *>(bytes)) T(krys::move(value));
        std::memcpy(payload, bytes, std::min(sizeof(T), InlineSize));
      }
      else
      {
        static_assert(alignof(T) <= BoxValueOffset, "the value follows the header");
        const BoxHeader *box = new Box<T>(krys::move(value));
        std::memcpy(payload, static_cast<const void *>(&box), sizeof(box));
      }
    }

    template <typename T>
    KRYS_NODISCARD static const T &Get(const std::byte *payload) noexcept
    {
      if constexpr (IsInline<T>)
      {
        return *std::launder(reinterpret_cast<const T *>(payload));
      }
      else
      {
        return static_cast<const Box<T> &>(HeaderOf(payload)).Value;
      }
    }

    KRYS_NODISCARD static const BoxHeader &HeaderOf(const std::byte *payload) noexcept
    {
      const BoxHeader *box = nullptr;
      std::memcpy(static_cast<void *>(&box), payload, sizeof(box));
      return *box;
    }

    /// @brief The address of the value in @p payload, whose type has @p operations.
    KRYS_NODISCARD static inline const void *Data(const SpecifiedOperations &operations,
                                                  const std::byte *payload) noexcept;
  };

  /// @brief What a declaration does with a value of its property's specified type, which it finds from the
  /// property's id. The functions taking `const void *` are given the address of a value of the type.
  struct SpecifiedOperations
  {
    /// @brief Whether declarations hold the type in a shared box rather than in place.
    bool IsBoxed;
    /// @brief Copies a value held in place into a payload, or null if copying its bytes does that.
    void (*Copy)(std::byte *, const void *) noexcept;
    /// @brief Destroys a value held in place, or null if there's nothing to do.
    void (*Destroy)(void *) noexcept;
    void (*DeleteBox)(const SpecifiedStorage::BoxHeader &) noexcept;

    CSSOMString (*CssText)(const void *, const SerialisationContext &) noexcept;
    bool (*Equals)(const void *, const void *) noexcept;
    ValueId (*Keyword)(const void *) noexcept;
    Maybe<ValueNumber> (*Number)(const void *) noexcept;
    bool (*MayDependOnBaseUrl)(const void *) noexcept;
    bool (*TraverseSubresources)(const void *, const Func<bool(const CachedResource &)> &) noexcept;
    void (*CollectComputedStyleDependencies)(const void *, ComputedStyleDependencies &) noexcept;

    // The rest are null unless the type is a list that is read an item at a time.

    size_t (*ItemCount)(const void *) noexcept;
    /// @brief Stores a list of one of the value's items in a payload.
    void (*ConstructItem)(std::byte *, const void *, size_t) noexcept;
    /// @brief Stores a list of both values' items in a payload.
    void (*ConstructJoined)(std::byte *, const void *, const void *) noexcept;
  };

  inline const void *SpecifiedStorage::Data(const SpecifiedOperations &operations,
                                            const std::byte *payload) noexcept
  {
    return operations.IsBoxed ? reinterpret_cast<const std::byte *>(&HeaderOf(payload)) + BoxValueOffset
                              : payload;
  }

  /// @brief The operations of a specified type. A property's type is instantiated once, in the source file
  /// its header goes with; the members are defined in `SpecifiedType.hpp`.
  template <typename T>
  struct SpecifiedType
  {
    static const SpecifiedOperations Operations;

  private:
    KRYS_NODISCARD static const T &Of(const void *value) noexcept
    {
      return *static_cast<const T *>(value);
    }

    static void Copy(std::byte *payload, const void *value) noexcept;

    static void Destroy(void *value) noexcept;

    static void DeleteBox(const SpecifiedStorage::BoxHeader &box) noexcept;

    KRYS_NODISCARD static CSSOMString CssText(const void *value,
                                              const SerialisationContext &context) noexcept;

    KRYS_NODISCARD static bool Equals(const void *a, const void *b) noexcept;

    KRYS_NODISCARD static ValueId Keyword(const void *value) noexcept;

    KRYS_NODISCARD static Maybe<ValueNumber> Number(const void *value) noexcept;

    KRYS_NODISCARD static bool MayDependOnBaseUrl(const void *value) noexcept;

    KRYS_NODISCARD static bool
      TraverseSubresources(const void *value, const Func<bool(const CachedResource &)> &handler) noexcept;

    static void CollectComputedStyleDependencies(const void *value,
                                                 ComputedStyleDependencies &dependencies) noexcept;
  };

  /// @brief The operations of longhand @p id's specified type. Defined in the generated
  /// `PropertySpecified.cpp`.
  /// @pre @p id is a longhand or `PropertyId::Custom`.
  KRYS_NODISCARD const SpecifiedOperations &OperationsOfProperty(PropertyId id) noexcept;
}
