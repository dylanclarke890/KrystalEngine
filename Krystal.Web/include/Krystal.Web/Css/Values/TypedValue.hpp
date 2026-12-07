#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/IterationStatus.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"
#include <memory>
#include <tuple>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  /// @brief Whether properties take comma-separated lists of @p T that are read an item at a time, such as
  /// the layers of `background-image`. Their values are `TypedValue<CommaSeparatedList<T>>`s.
  template <typename T>
  constexpr inline bool IsListItem = false;

  namespace detail
  {
    template <typename T>
    constexpr inline bool IsItemList = false;

    template <typename T>
    constexpr inline bool IsItemList<CommaSeparatedList<T>> = IsListItem<T>;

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
  }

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
  }

  /// @brief A `Value` holding a property's strongly typed specified value, so the property can parse into its
  /// own type while declaration blocks still hold `Value`s.
  /// @details Every typed value shares `ValueType::Typed`; the held type's operations (serialisation,
  /// comparison, its children and its destruction) are reached through a table each `TypedValue<T>` shares.
  // FIXME: Remove once declarations hold typed values directly instead of `Value`s.
  class TypedValueBase : public Value
  {
  protected:
    /// @brief The operations of a held type.
    struct Operations
    {
      CSSOMString (*CssText)(const TypedValueBase &, const SerialisationContext &) noexcept;
      bool (*Equals)(const TypedValueBase &, const TypedValueBase &) noexcept;
      IterationStatus (*VisitChildren)(const TypedValueBase &,
                                       KRYS_NOESCAPE const Func<IterationStatus(Value &)> &) noexcept;
      css::ValueId (*Keyword)(const TypedValueBase &) noexcept;
      Maybe<ValueNumber> (*Number)(const TypedValueBase &) noexcept;
      bool (*MayDependOnBaseUrl)(const TypedValueBase &) noexcept;
      bool (*TraverseSubresources)(const TypedValueBase &,
                                   const Func<bool(const CachedResource &)> &) noexcept;
      void (*CollectComputedStyleDependencies)(const TypedValueBase &,
                                               css::ComputedStyleDependencies &) noexcept;
      void (*Destroy)(TypedValueBase &) noexcept;
      /// @brief Null unless the type is a list item.
      Ref<Value> (*CreateList)(Span<const Ref<Value>>) noexcept;
      /// @brief Null, as `Item` is, unless the type is a list of items.
      size_t (*ItemCount)(const TypedValueBase &) noexcept;
      Ref<Value> (*Item)(const TypedValueBase &, size_t) noexcept;
    };

  private:
    const Operations *_operations;

  protected:
    explicit TypedValueBase(const Operations &operations) noexcept
        : Value(ValueType::Typed), _operations(&operations)
    {
    }

  public:
    /// @brief Whether this holds a @p T.
    template <typename T>
    KRYS_NODISCARD bool Holds() const noexcept;

    KRYS_NODISCARD CSSOMString CustomCSSText(const SerialisationContext &context) const noexcept
    {
      return _operations->CssText(*this, context);
    }

    KRYS_NODISCARD bool Equals(const TypedValueBase &other) const noexcept
    {
      return _operations == other._operations && _operations->Equals(*this, other);
    }

    KRYS_NODISCARD IterationStatus
      CustomVisitChildren(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func) const noexcept
    {
      return _operations->VisitChildren(*this, func);
    }

    /// @brief Adds the held value to @p seed by its serialisation, which equal values share.
    KRYS_NODISCARD bool AddDerivedHash(size_t &seed) const noexcept
    {
      seed = CombineFastHashes(seed, CustomCSSText(DefaultSerialisationContext()));
      return true;
    }

    /// @brief Whether the held value, or a value it contains, holds a URL that may resolve differently
    /// against another base URL.
    KRYS_NODISCARD bool CustomMayDependOnBaseUrl() const noexcept
    {
      if (_operations->MayDependOnBaseUrl(*this))
      {
        return true;
      }

      bool mayDepend = false;
      std::ignore = CustomVisitChildren(
        [&](Value &child)
        {
          mayDepend = child.MayDependOnBaseUrl();
          return mayDepend ? IterationStatus::Done : IterationStatus::Continue;
        });
      return mayDepend;
    }

    /// @brief Calls @p handler with the resources loaded for the held value and the values it contains.
    KRYS_NODISCARD bool
      CustomTraverseSubresources(const Func<bool(const CachedResource &)> &handler) const noexcept
    {
      if (_operations->TraverseSubresources(*this, handler))
      {
        return true;
      }

      bool handled = false;
      std::ignore = CustomVisitChildren(
        [&](Value &child)
        {
          handled = child.TraverseSubresources(handler);
          return handled ? IterationStatus::Done : IterationStatus::Continue;
        });
      return handled;
    }

    /// @brief The keyword the held value is, if it's only a keyword; otherwise `ValueId::Invalid`.
    KRYS_NODISCARD css::ValueId Keyword() const noexcept
    {
      return _operations->Keyword(*this);
    }

    /// @brief The number or calc() the held value is; otherwise null.
    KRYS_NODISCARD Maybe<ValueNumber> HeldNumber() const noexcept
    {
      return _operations->Number(*this);
    }

    /// @brief Adds the computed style the held value depends on (its units' fonts, viewport and so on).
    void CollectComputedStyleDependencies(css::ComputedStyleDependencies &dependencies) const noexcept
    {
      _operations->CollectComputedStyleDependencies(*this, dependencies);
    }

    /// @brief The comma-separated list of @p items.
    /// @pre There's at least one item, and all hold the same type, one that is a list item.
    KRYS_NODISCARD static Ref<Value> CreateList(Span<const Ref<Value>> items) noexcept;

    /// @brief Whether this holds a list of items, which `ItemCount` and `Item` are for.
    KRYS_NODISCARD bool IsList() const noexcept
    {
      return _operations->ItemCount != nullptr;
    }

    KRYS_NODISCARD size_t ItemCount() const noexcept
    {
      krys_debug_assert(IsList());
      return _operations->ItemCount(*this);
    }

    KRYS_NODISCARD Ref<Value> Item(size_t index) const noexcept
    {
      krys_debug_assert(IsList() && index < ItemCount());
      return _operations->Item(*this, index);
    }

    /// @brief Destroys the value as the `TypedValue` it is, for `Value`'s destroying delete.
    void Destroy() noexcept
    {
      _operations->Destroy(*this);
    }
  };

  /// @brief A `Value` holding a @p T, a property's specified value.
  template <typename T>
  class TypedValue final : public TypedValueBase
  {
    friend class TypedValueBase;

  private:
    T _value;

    static const Operations TypeOperations;

    explicit TypedValue(T &&value) noexcept : TypedValueBase(TypeOperations), _value(krys::move(value))
    {
    }

  public:
    KRYS_NODISCARD static Ref<TypedValue> Create(T value) noexcept
    {
      return AdoptRef(*new TypedValue(krys::move(value)));
    }

    KRYS_NODISCARD const T &Get() const noexcept
    {
      return _value;
    }

  private:
    KRYS_NODISCARD static const TypedValue &Of(const TypedValueBase &value) noexcept
    {
      return static_cast<const TypedValue &>(value);
    }

    KRYS_NODISCARD static CSSOMString CssTextOf(const TypedValueBase &value,
                                                const SerialisationContext &context) noexcept
    {
      return Serialise(context, Of(value)._value);
    }

    KRYS_NODISCARD static bool EqualsOf(const TypedValueBase &a, const TypedValueBase &b) noexcept
    {
      return Of(a)._value == Of(b)._value;
    }

    KRYS_NODISCARD static IterationStatus
      VisitChildrenOf(const TypedValueBase &value,
                      KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func) noexcept
    {
      return VisitValueChildren(func, Of(value)._value);
    }

    KRYS_NODISCARD static css::ValueId KeywordOf(const TypedValueBase &value) noexcept
    {
      return detail::TypedKeyword(Of(value)._value);
    }

    KRYS_NODISCARD static Maybe<ValueNumber> NumberOf(const TypedValueBase &value) noexcept
    {
      return detail::TypedNumber(Of(value)._value);
    }

    KRYS_NODISCARD static bool MayDependOnBaseUrlOf(const TypedValueBase &value) noexcept
    {
      return MayDependOnBaseUrlIn(Of(value)._value);
    }

    KRYS_NODISCARD static bool
      TraverseSubresourcesOf(const TypedValueBase &value,
                             const Func<bool(const CachedResource &)> &handler) noexcept
    {
      return TraverseSubresourcesIn(handler, Of(value)._value);
    }

    static void CollectComputedStyleDependenciesOf(const TypedValueBase &value,
                                                   css::ComputedStyleDependencies &dependencies) noexcept
    {
      css::CollectComputedStyleDependencies(dependencies, Of(value)._value);
    }

    static void DestroyOf(TypedValueBase &value) noexcept
    {
      auto *typed = static_cast<TypedValue *>(&value);
      std::destroy_at(typed);
      ::operator delete(typed);
    }
  };

  namespace detail
  {
    /// @brief The list operations of @p T, null where they don't apply.
    template <typename T>
    struct ListOperations
    {
      constexpr static Ref<Value> (*CreateList)(Span<const Ref<Value>>) noexcept = nullptr;
      constexpr static size_t (*ItemCount)(const TypedValueBase &) noexcept = nullptr;
      constexpr static Ref<Value> (*Item)(const TypedValueBase &, size_t) noexcept = nullptr;
    };

    template <typename T>
    requires(IsListItem<T>)
    struct ListOperations<T>
    {
      KRYS_NODISCARD static Ref<Value> CreateList(Span<const Ref<Value>> items) noexcept
      {
        CommaSeparatedList<T> list;
        list.Value.reserve(items.size());
        for (const auto &item : items)
        {
          krys_debug_assert(item->Type() == ValueType::Typed);
          krys_debug_assert(static_cast<const TypedValueBase &>(*item).template Holds<T>());
          list.Value.push_back(static_cast<const TypedValue<T> &>(*item).Get());
        }
        return TypedValue<CommaSeparatedList<T>>::Create(krys::move(list));
      }

      constexpr static size_t (*ItemCount)(const TypedValueBase &) noexcept = nullptr;
      constexpr static Ref<Value> (*Item)(const TypedValueBase &, size_t) noexcept = nullptr;
    };

    template <typename T>
    requires(IsListItem<T>)
    struct ListOperations<CommaSeparatedList<T>>
    {
      constexpr static Ref<Value> (*CreateList)(Span<const Ref<Value>>) noexcept = nullptr;

      KRYS_NODISCARD static size_t ItemCount(const TypedValueBase &value) noexcept
      {
        return static_cast<const TypedValue<CommaSeparatedList<T>> &>(value).Get().size();
      }

      KRYS_NODISCARD static Ref<Value> Item(const TypedValueBase &value, size_t index) noexcept
      {
        return TypedValue<T>::Create(
          static_cast<const TypedValue<CommaSeparatedList<T>> &>(value).Get()[index]);
      }
    };
  }

  template <typename T>
  const TypedValueBase::Operations TypedValue<T>::TypeOperations {
    .CssText = &TypedValue::CssTextOf,
    .Equals = &TypedValue::EqualsOf,
    .VisitChildren = &TypedValue::VisitChildrenOf,
    .Keyword = &TypedValue::KeywordOf,
    .Number = &TypedValue::NumberOf,
    .MayDependOnBaseUrl = &TypedValue::MayDependOnBaseUrlOf,
    .TraverseSubresources = &TypedValue::TraverseSubresourcesOf,
    .CollectComputedStyleDependencies = &TypedValue::CollectComputedStyleDependenciesOf,
    .Destroy = &TypedValue::DestroyOf,
    .CreateList = detail::ListOperations<T>::CreateList,
    .ItemCount = detail::ListOperations<T>::ItemCount,
    .Item = detail::ListOperations<T>::Item,
  };

  template <typename T>
  bool TypedValueBase::Holds() const noexcept
  {
    return _operations == &TypedValue<T>::TypeOperations;
  }

  /// @brief @p value as the `Value` a declaration holds.
  // FIXME: Remove once declarations hold typed values directly instead of `Value`s.
  template <typename T>
  KRYS_NODISCARD Ref<Value> ToValue(T value) noexcept
  {
    return TypedValue<T>::Create(krys::move(value));
  }

  /// @brief As above, or null if there's no value.
  template <typename T>
  KRYS_NODISCARD RefPtr<Value> ToValue(Maybe<T> value) noexcept
  {
    return value ? RefPtr<Value> {TypedValue<T>::Create(krys::move(*value))} : nullptr;
  }

  KRYS_NODISCARD inline RefPtr<Value> ToValue(RefPtr<Value> value) noexcept
  {
    return value;
  }

  /// @brief The items of @p value if it's a list of them, otherwise @p value itself.
  KRYS_NODISCARD SmallList<Ref<Value>> ListItems(const Value &value) noexcept;
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::TypedValueBase)
  KRYS_NODISCARD static bool IsType(const krys::web::css::Value &value) noexcept
  {
    return value.Type() == krys::web::css::ValueType::Typed;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()

namespace krys
{
  template <typename T, typename Source>
  class TypeCastTraits<const web::css::TypedValue<T>, Source>
  {
  public:
    KRYS_NODISCARD constexpr static bool IsOfType(Source &source) noexcept
    {
      if constexpr (SameType<remove_cv_t<Source>, web::css::TypedValueBase>)
      {
        return source.template Holds<T>();
      }
      else
      {
        const auto *typed = DynamicDowncast<web::css::TypedValueBase>(source);
        return typed && typed->template Holds<T>();
      }
    }
  };
}
