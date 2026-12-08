#pragma once

#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Generic/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedStorage.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueNumber.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include <memory>
#include <tuple>

namespace krys::web::css
{
  namespace detail
  {
    template <ValueId C>
    KRYS_NODISCARD constexpr ValueId TypedKeyword(const KeywordValueConstant<C> &) noexcept
    {
      return C;
    }

    /// @brief A function isn't a keyword, even when its only argument is.
    template <ValueId C, typename T>
    KRYS_NODISCARD constexpr ValueId TypedKeyword(const FunctionNotation<C, T> &) noexcept
    {
      return ValueId::Invalid;
    }

    /// @brief The keyword @p value is, if it's only a keyword (through variants and single-value wrappers);
    /// otherwise `ValueId::Invalid`.
    template <typename T>
    KRYS_NODISCARD ValueId TypedKeyword(const T &value) noexcept
    {
      if constexpr (requires { value.Keyword(); })
      {
        auto keyword = value.Keyword();
        return keyword ? keyword->Value : ValueId::Invalid;
      }
      else if constexpr (IsItemList<T>)
      {
        return value.size() == 1uz ? TypedKeyword(value[0]) : ValueId::Invalid;
      }
      else if constexpr (VariantLike<T>)
      {
        return krys::SwitchOn(value, [](const auto &alternative) { return TypedKeyword(alternative); });
      }
      else if constexpr (TupleLike<T>)
      {
        if constexpr (std::tuple_size_v<T> == 1uz)
        {
          return TypedKeyword(get<0>(value));
        }
        else
        {
          return ValueId::Invalid;
        }
      }
      else
      {
        return ValueId::Invalid;
      }
    }

    KRYS_NODISCARD ValueNumber CalcNumber(const specified::calc::Value &calc) noexcept;

    /// @brief The number or calc() @p value is (through variants); otherwise null.
    template <typename T>
    KRYS_NODISCARD Maybe<ValueNumber> TypedNumber(const T &value) noexcept
    {
      if constexpr (IsNumericLiteral<T>)
      {
        return ValueNumber {.Value = static_cast<double>(value.Value), .Unit = ToUnitType(value.Unit)};
      }
      else if constexpr (specified::Calc<T>)
      {
        return CalcNumber(value.Calc());
      }
      else if constexpr (VariantLike<T>)
      {
        return krys::SwitchOn(value, [](const auto &alternative) -> Maybe<ValueNumber>
                              { return TypedNumber(alternative); });
      }
      else if constexpr (IsItemList<T>)
      {
        return value.size() == 1uz ? TypedNumber(value[0]) : null;
      }
      else
      {
        return null;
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
    requires(IsItemList<T>)
    struct ListOperations<T>
    {
      KRYS_NODISCARD static size_t ItemCount(const std::byte *payload) noexcept
      {
        return SpecifiedStorage::Get<T>(payload).size();
      }

      static void ConstructItem(std::byte *payload, const std::byte *from, size_t index) noexcept
      {
        T list;
        list.Value.push_back(SpecifiedStorage::Get<T>(from)[index]);
        SpecifiedStorage::Construct<T>(payload, krys::move(list));
      }

      static void ConstructJoined(std::byte *payload, const std::byte *a, const std::byte *b) noexcept
      {
        T list = SpecifiedStorage::Get<T>(a);
        const auto &added = SpecifiedStorage::Get<T>(b);
        list.Value.reserve(list.size() + added.size());
        for (const auto &item : added)
        {
          list.Value.push_back(item);
        }
        SpecifiedStorage::Construct<T>(payload, krys::move(list));
      }
    };
  }

  template <typename T>
  void SpecifiedType<T>::Copy(std::byte *payload, const std::byte *from) noexcept
  {
    using Stored = SpecifiedStorage::Stored<T>;
    new (static_cast<void *>(payload)) Stored(SpecifiedStorage::StoredIn<T>(from));
  }

  template <typename T>
  void SpecifiedType<T>::Relocate(std::byte *payload, std::byte *from) noexcept
  {
    using Stored = SpecifiedStorage::Stored<T>;
    auto &stored = SpecifiedStorage::StoredIn<T>(from);
    new (static_cast<void *>(payload)) Stored(krys::move(stored));
    std::destroy_at(&stored);
  }

  template <typename T>
  void SpecifiedType<T>::Destroy(std::byte *payload) noexcept
  {
    std::destroy_at(&SpecifiedStorage::StoredIn<T>(payload));
  }

  template <typename T>
  CSSOMString SpecifiedType<T>::CssText(const std::byte *payload) noexcept
  {
    return Serialise(Of(payload));
  }

  template <typename T>
  bool SpecifiedType<T>::Equals(const std::byte *a, const std::byte *b) noexcept
  {
    return Of(a) == Of(b);
  }

  template <typename T>
  ValueId SpecifiedType<T>::Keyword(const std::byte *payload) noexcept
  {
    return detail::TypedKeyword(Of(payload));
  }

  template <typename T>
  Maybe<ValueNumber> SpecifiedType<T>::Number(const std::byte *payload) noexcept
  {
    return detail::TypedNumber(Of(payload));
  }

  template <typename T>
  bool SpecifiedType<T>::MayDependOnBaseUrl(const std::byte *payload) noexcept
  {
    return MayDependOnBaseUrlIn(Of(payload));
  }

  template <typename T>
  bool SpecifiedType<T>::TraverseSubresources(const std::byte *payload,
                                              const Func<bool(const CachedResource &)> &handler) noexcept
  {
    return TraverseSubresourcesIn(handler, Of(payload));
  }

  template <typename T>
  void SpecifiedType<T>::CollectDependencies(const std::byte *payload,
                                             ComputedStyleDependencies &dependencies) noexcept
  {
    css::CollectDependencies(dependencies, Of(payload));
  }

  template <typename T>
  const SpecifiedOperations SpecifiedType<T>::Operations {
    .IsBoxed = !SpecifiedStorage::IsInline<T>,
    .Copy = TriviallyCopyable<SpecifiedStorage::Stored<T>> ? nullptr : &SpecifiedType::Copy,
    .Relocate = TriviallyCopyable<SpecifiedStorage::Stored<T>> ? nullptr : &SpecifiedType::Relocate,
    .Destroy = TriviallyDestructible<SpecifiedStorage::Stored<T>> ? nullptr : &SpecifiedType::Destroy,
    .CssText = &SpecifiedType::CssText,
    .Equals = &SpecifiedType::Equals,
    .Keyword = &SpecifiedType::Keyword,
    .Number = &SpecifiedType::Number,
    .MayDependOnBaseUrl = &SpecifiedType::MayDependOnBaseUrl,
    .TraverseSubresources = &SpecifiedType::TraverseSubresources,
    .CollectDependencies = &SpecifiedType::CollectDependencies,
    .ItemCount = detail::ListOperations<T>::ItemCount,
    .ConstructItem = detail::ListOperations<T>::ConstructItem,
    .ConstructJoined = detail::ListOperations<T>::ConstructJoined,
  };
}
