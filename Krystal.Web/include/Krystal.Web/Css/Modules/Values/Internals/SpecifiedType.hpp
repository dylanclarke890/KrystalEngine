#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedStorage.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueNumber.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Concepts.hpp"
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
  CSSOMString SpecifiedType<T>::CssText(const std::byte *payload,
                                        const SerialisationContext &context) noexcept
  {
    return Serialise(context, Of(payload));
  }

  template <typename T>
  bool SpecifiedType<T>::Equals(const std::byte *a, const std::byte *b) noexcept
  {
    return Of(a) == Of(b);
  }

  template <typename T>
  ValueId SpecifiedType<T>::Keyword(const std::byte *payload) noexcept
  {
    return SpecifiedKeyword(Of(payload));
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
  void SpecifiedType<T>::CollectComputedStyleDependencies(const std::byte *payload,
                                                          ComputedStyleDependencies &dependencies) noexcept
  {
    css::CollectComputedStyleDependencies(dependencies, Of(payload));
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
    .CollectComputedStyleDependencies = &SpecifiedType::CollectComputedStyleDependencies,
    .ItemCount = detail::ListOperations<T>::ItemCount,
    .ConstructItem = detail::ListOperations<T>::ConstructItem,
    .ConstructJoined = detail::ListOperations<T>::ConstructJoined,
  };
}
