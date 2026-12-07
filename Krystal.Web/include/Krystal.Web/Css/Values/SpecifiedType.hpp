#pragma once

#include "Krystal.Web/Css/Modules/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/SpecifiedKeyword.hpp"
#include "Krystal.Web/Css/Values/SpecifiedStorage.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"
#include "Krystal.Web/Css/Values/ValueNumber.hpp"
#include <memory>

namespace krys::web::css
{
  namespace detail
  {
    KRYS_NODISCARD ValueNumber CalcNumber(const specified::calc::Value &calc) noexcept;

    /// @brief The number or calc() @p value is (through variants); otherwise null.
    template <typename T>
    KRYS_NODISCARD Maybe<ValueNumber> TypedNumber(const T &value) noexcept
    {
      if constexpr (NumericRaw<T>)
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
      constexpr static size_t (*ItemCount)(const void *) noexcept = nullptr;
      constexpr static void (*ConstructItem)(std::byte *, const void *, size_t) noexcept = nullptr;
      constexpr static void (*ConstructJoined)(std::byte *, const void *, const void *) noexcept = nullptr;
    };

    template <typename T>
    requires(IsItemList<T>)
    struct ListOperations<T>
    {
      KRYS_NODISCARD static size_t ItemCount(const void *value) noexcept
      {
        return static_cast<const T *>(value)->size();
      }

      static void ConstructItem(std::byte *payload, const void *value, size_t index) noexcept
      {
        T list;
        list.Value.push_back((*static_cast<const T *>(value))[index]);
        SpecifiedStorage::Construct<T>(payload, krys::move(list));
      }

      static void ConstructJoined(std::byte *payload, const void *a, const void *b) noexcept
      {
        T list = *static_cast<const T *>(a);
        const auto &added = *static_cast<const T *>(b);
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
  void SpecifiedType<T>::Copy(std::byte *payload, const void *value) noexcept
  {
    if constexpr (SpecifiedStorage::IsInline<T>)
    {
      SpecifiedStorage::Construct<T>(payload, T(Of(value)));
    }
  }

  template <typename T>
  void SpecifiedType<T>::Destroy(void *value) noexcept
  {
    std::destroy_at(static_cast<T *>(value));
  }

  template <typename T>
  void SpecifiedType<T>::DeleteBox(const SpecifiedStorage::BoxHeader &box) noexcept
  {
    delete static_cast<const SpecifiedStorage::Box<T> *>(&box);
  }

  template <typename T>
  CSSOMString SpecifiedType<T>::CssText(const void *value, const SerialisationContext &context) noexcept
  {
    return Serialise(context, Of(value));
  }

  template <typename T>
  bool SpecifiedType<T>::Equals(const void *a, const void *b) noexcept
  {
    return Of(a) == Of(b);
  }

  template <typename T>
  ValueId SpecifiedType<T>::Keyword(const void *value) noexcept
  {
    return SpecifiedKeyword(Of(value));
  }

  template <typename T>
  Maybe<ValueNumber> SpecifiedType<T>::Number(const void *value) noexcept
  {
    return detail::TypedNumber(Of(value));
  }

  template <typename T>
  bool SpecifiedType<T>::MayDependOnBaseUrl(const void *value) noexcept
  {
    return MayDependOnBaseUrlIn(Of(value));
  }

  template <typename T>
  bool SpecifiedType<T>::TraverseSubresources(const void *value,
                                              const Func<bool(const CachedResource &)> &handler) noexcept
  {
    return TraverseSubresourcesIn(handler, Of(value));
  }

  template <typename T>
  void SpecifiedType<T>::CollectComputedStyleDependencies(const void *value,
                                                          ComputedStyleDependencies &dependencies) noexcept
  {
    css::CollectComputedStyleDependencies(dependencies, Of(value));
  }

  template <typename T>
  const SpecifiedOperations SpecifiedType<T>::Operations {
    .IsBoxed = !SpecifiedStorage::IsInline<T>,
    .Copy = TriviallyCopyConstructible<T> ? nullptr : &SpecifiedType::Copy,
    .Destroy = TriviallyDestructible<T> ? nullptr : &SpecifiedType::Destroy,
    .DeleteBox = &SpecifiedType::DeleteBox,
    .CssText = &SpecifiedType::CssText,
    .Equals = &SpecifiedType::Equals,
    .Keyword = &SpecifiedType::Keyword,
    .Number = &SpecifiedType::Number,
    .MayDependOnBaseUrl = &SpecifiedType::MayDependOnBaseUrl,
    .TraverseSubresources = &SpecifiedType::TraverseSubresources,
    .CollectComputedStyleDependencies = &SpecifiedType::CollectComputedStyleDependencies,
    .ItemCount = detail::ListOperations<T>::ItemCount,
    .ConstructItem = detail::ListOperations<T>::ConstructItem,
    .ConstructJoined = detail::ListOperations<T>::ConstructJoined,
  };
}
