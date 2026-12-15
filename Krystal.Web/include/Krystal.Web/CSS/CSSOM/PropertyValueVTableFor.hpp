#pragma once

#include "Krystal.Web/CSS/CSSOM/PropertyValueStorage.hpp"
#include "Krystal.Web/CSS/CSSOM/PropertyValueVTable.hpp"
#include "Krystal.Web/CSS/CSSOM/TypedNumber.hpp"
#include "Krystal.Web/CSS/Values/Computed/FunctionNotation.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Concepts.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/RangeLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/TraverseSubresourcesIn.hpp"
#include <memory>
#include <tuple>

namespace krys::web::css
{
  namespace detail
  {
    template <KeywordId C>
    KRYS_NODISCARD constexpr KeywordId TypedKeyword(const Keyword<C> &) noexcept
    {
      return C;
    }

    /// @brief A function isn't a keyword, even when its only argument is.
    template <KeywordId C, typename T>
    KRYS_NODISCARD constexpr KeywordId TypedKeyword(const computed::FunctionNotation<C, T> &) noexcept
    {
      return KeywordId::Invalid;
    }

    /// @brief The keyword @p value is, if it's only a keyword (through variants and single-value wrappers);
    /// otherwise `KeywordId::Invalid`.
    template <typename T>
    KRYS_NODISCARD KeywordId TypedKeyword(const T &value) noexcept
    {
      if constexpr (specified::FunctionOrDerived<T>)
      {
        // A function isn't a keyword, even when its only argument is.
        return KeywordId::Invalid;
      }
      else if constexpr (requires { value.Keyword(); })
      {
        auto keyword = value.Keyword();
        return keyword ? keyword->Value : KeywordId::Invalid;
      }
      else if constexpr (KeywordEnum<T>)
      {
        static_assert(HasSingleKeywords<T>(),
                      "A specified value has to keep the keyword it was written with");
        return ToKeywordId(value);
      }
      else if constexpr (ItemList<T>)
      {
        return value.size() == 1uz ? TypedKeyword(value[0]) : KeywordId::Invalid;
      }
      else if constexpr (VariantLike<T>)
      {
        return krys::SwitchOn(value, [](const auto &alternative) { return TypedKeyword(alternative); });
      }
      else if constexpr (TupleLike<T>)
      {
        // A value with only one part written is that part, as `dot` is in `[ filled | open ] || [ dot | ...
        // ]`.
        auto written = 0uz;
        auto keyword = KeywordId::Invalid;
        auto take = [&](const auto &part)
        {
          if constexpr (OptionalLike<remove_cvref_t<decltype(part)>>)
          {
            if (!part)
            {
              return;
            }
            ++written;
            keyword = TypedKeyword(*part);
          }
          else
          {
            ++written;
            keyword = TypedKeyword(part);
          }
        };
        [&]<size_t... I>(std::index_sequence<I...>)
        {
          (take(GetPart<I>(value)), ...);
        }(std::make_index_sequence<PartCount<T>> {});
        return written == 1uz ? keyword : KeywordId::Invalid;
      }
      else
      {
        return KeywordId::Invalid;
      }
    }

    /// @brief The list operations of @p T, null unless it's a list that is read an item at a time.
    template <typename T>
    struct ListOperations
    {
      constexpr static size_t (*ItemCount)(const std::byte *) noexcept = nullptr;
      constexpr static void (*ConstructItem)(std::byte *, const std::byte *, size_t) noexcept = nullptr;
      constexpr static void (*ConstructJoined)(std::byte *, const std::byte *,
                                               const std::byte *) noexcept = nullptr;
    };

    template <typename T>
    requires(ItemList<T>)
    struct ListOperations<T>
    {
      KRYS_NODISCARD static size_t ItemCount(const std::byte *payload) noexcept
      {
        return PropertyValueStorage::Get<T>(payload).size();
      }

      static void ConstructItem(std::byte *payload, const std::byte *from, size_t index) noexcept
      {
        T list;
        list->push_back(PropertyValueStorage::Get<T>(from)[index]);
        PropertyValueStorage::Construct<T>(payload, krys::move(list));
      }

      static void ConstructJoined(std::byte *payload, const std::byte *a, const std::byte *b) noexcept
      {
        T list = PropertyValueStorage::Get<T>(a);
        const auto &added = PropertyValueStorage::Get<T>(b);
        list->reserve(list.size() + added.size());
        for (const auto &item : added)
        {
          list->push_back(item);
        }
        PropertyValueStorage::Construct<T>(payload, krys::move(list));
      }
    };

    /// @brief The functions of @p T's vtable, which are given the payloads of declarations of one.
    template <typename T>
    struct PropertyValueFunctions
    {
      static void Copy(std::byte *payload, const std::byte *from) noexcept
      {
        using Stored = PropertyValueStorage::Stored<T>;
        new (static_cast<void *>(payload)) Stored(PropertyValueStorage::StoredIn<T>(from));
      }

      static void Relocate(std::byte *payload, std::byte *from) noexcept
      {
        using Stored = PropertyValueStorage::Stored<T>;
        auto &stored = PropertyValueStorage::StoredIn<T>(from);
        new (static_cast<void *>(payload)) Stored(krys::move(stored));
        std::destroy_at(&stored);
      }

      static void Destroy(std::byte *payload) noexcept
      {
        std::destroy_at(&PropertyValueStorage::StoredIn<T>(payload));
      }

      KRYS_NODISCARD static CSSOMString CssText(const std::byte *payload) noexcept
      {
        return Serialise(PropertyValueStorage::Get<T>(payload));
      }

      KRYS_NODISCARD static bool Equals(const std::byte *a, const std::byte *b) noexcept
      {
        return PropertyValueStorage::Get<T>(a) == PropertyValueStorage::Get<T>(b);
      }

      KRYS_NODISCARD static KeywordId Keyword(const std::byte *payload) noexcept
      {
        return detail::TypedKeyword(PropertyValueStorage::Get<T>(payload));
      }

      KRYS_NODISCARD static Maybe<ValueNumber> Number(const std::byte *payload) noexcept
      {
        return TypedNumber(PropertyValueStorage::Get<T>(payload));
      }

      KRYS_NODISCARD static bool MayDependOnBaseUrl(const std::byte *payload) noexcept
      {
        return MayDependOnBaseUrlIn(PropertyValueStorage::Get<T>(payload));
      }

      KRYS_NODISCARD static bool
        TraverseSubresources(const std::byte *payload,
                             const Func<bool(const CachedResource &)> &handler) noexcept
      {
        return TraverseSubresourcesIn(handler, PropertyValueStorage::Get<T>(payload));
      }

      static void CollectDependencies(const std::byte *payload,
                                      ComputedStyleDependencies &dependencies) noexcept
      {
        css::CollectDependencies(dependencies, PropertyValueStorage::Get<T>(payload));
      }
    };
  }

  /// @brief The functions a declaration needs for a value of specified type @p T.
  /// @note Only the generated `PropertySpecified.cpp` uses it, so each one is compiled once.
  template <typename T>
  constexpr inline PropertyValueVTable PropertyValueVTableFor {
    .Type = &PropertyValueTag<T>,
    .IsBoxed = !PropertyValueStorage::IsInline<T>,
    .Copy =
      TriviallyCopyable<PropertyValueStorage::Stored<T>> ? nullptr : &detail::PropertyValueFunctions<T>::Copy,
    .Relocate = TriviallyCopyable<PropertyValueStorage::Stored<T>>
                  ? nullptr
                  : &detail::PropertyValueFunctions<T>::Relocate,
    .Destroy = TriviallyDestructible<PropertyValueStorage::Stored<T>>
                 ? nullptr
                 : &detail::PropertyValueFunctions<T>::Destroy,
    .CssText = &detail::PropertyValueFunctions<T>::CssText,
    .Equals = &detail::PropertyValueFunctions<T>::Equals,
    .Keyword = &detail::PropertyValueFunctions<T>::Keyword,
    .Number = &detail::PropertyValueFunctions<T>::Number,
    .MayDependOnBaseUrl = &detail::PropertyValueFunctions<T>::MayDependOnBaseUrl,
    .TraverseSubresources = &detail::PropertyValueFunctions<T>::TraverseSubresources,
    .CollectDependencies = &detail::PropertyValueFunctions<T>::CollectDependencies,
    .ItemCount = detail::ListOperations<T>::ItemCount,
    .ConstructItem = detail::ListOperations<T>::ConstructItem,
    .ConstructJoined = detail::ListOperations<T>::ConstructJoined,
  };
}
