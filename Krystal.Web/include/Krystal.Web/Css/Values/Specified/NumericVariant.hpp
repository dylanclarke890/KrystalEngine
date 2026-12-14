#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericStorage.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <utility>

namespace krys::web::css::specified
{
  /// @brief One of several keywords and numeric types, such as a `line-height`'s `normal`, `<number>` or
  /// `<length-percentage>`.
  ///
  /// A `Variant` of them would have a tag for the alternative as well as each number's own for its unit. This
  /// has one tag for both, so that a declaration can hold it in place. Alternatives are made when they're
  /// asked for, so they're given by value and not by reference.
  template <typename... Ts>
  requires((PrimitiveKeyword<Ts> || Numeric<Ts>) && ...)
  struct NumericVariant
  {
  private:
    using Tag = uint8;

    /// @brief The tags an alternative has: one for a keyword, and one for each unit for a number. A
    /// `calc()` has its number's first.
    template <typename T>
    KRYS_NODISCARD consteval static size_t TagCount() noexcept
    {
      if constexpr (PrimitiveKeyword<T>)
      {
        return 1uz;
      }
      else
      {
        return T::UnitTraits::Count;
      }
    }

    template <typename T>
    KRYS_NODISCARD consteval static size_t FirstTag() noexcept
    {
      auto tag = 0uz;
      (void)((SameType<T, Ts> || ((tag += TagCount<Ts>()), false)) || ...);
      return tag;
    }

    static_assert((TagCount<Ts>() + ...) < NumericStorage::EmptyTag,
                  "the alternatives need more tags than there are");

    friend struct MarkableTraits<NumericVariant>;

    NumericStorage _storage;

    explicit NumericVariant(NumericStorage storage) noexcept : _storage {krys::move(storage)}
    {
    }

  public:
    /// @brief Parses a @p T, which is derived from this.
    template <typename T>
    using ParseAs = css::detail::ParseFirstOf<T, Ts...>;

    template <SameAsAnyOf<Ts...> T>
    NumericVariant(const T &value) noexcept : _storage {StorageOf(value)}
    {
    }

    /// @brief The number that can be made from @p args, such as a literal or a unit and a value, if only one
    /// can.
    template <typename... TArgs>
    requires(!(sizeof...(TArgs) == 1uz && (SameAsAnyOf<TArgs, Ts..., NumericVariant> && ...))
             && (static_cast<int>(Numeric<Ts> && ConstructibleFrom<Ts, const TArgs &...>) + ...) == 1)
    NumericVariant(const TArgs &...args) noexcept : _storage {StorageOfNumberFrom(args...)}
    {
    }

    template <SameAsAnyOf<Ts...>... Us>
    NumericVariant(const Variant<Us...> &value) noexcept
        : _storage {krys::SwitchOn(value, [](const auto &alternative) { return StorageOf(alternative); })}
    {
    }

    KRYS_NODISCARD bool operator==(const NumericVariant &) const noexcept = default;

    /// @brief The alternative @p T, if it's the one held; otherwise null.
    template <SameAsAnyOf<Ts...> T>
    KRYS_NODISCARD Maybe<T> TryGet() const noexcept
    {
      return HoldsAlternative<T>() ? Maybe<T> {As<T>()} : null;
    }

    // MARK: Variant-Like Conformance

    template <SameAsAnyOf<Ts...> T>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept
    {
      return _storage.Tag() >= FirstTag<T>() && _storage.Tag() < FirstTag<T>() + TagCount<T>();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      return Visit<decltype(visitor), Ts...>(visitor);
    }

  private:
    template <typename T>
    KRYS_NODISCARD static NumericStorage StorageOf(const T &value) noexcept
    {
      if constexpr (PrimitiveKeyword<T>)
      {
        return {static_cast<Tag>(FirstTag<T>()), 0.0};
      }
      else
      {
        return value.Storage().WithTag(static_cast<Tag>(FirstTag<T>() + value.Storage().Tag()));
      }
    }

    template <typename... TArgs>
    KRYS_NODISCARD static NumericStorage StorageOfNumberFrom(const TArgs &...args) noexcept
    {
      NumericStorage result {Tag {0}, 0.0};
      auto tryMake = [&]<typename T>(std::type_identity<T>)
      {
        if constexpr (Numeric<T> && ConstructibleFrom<T, const TArgs &...>)
        {
          result = StorageOf(T(args...));
        }
      };
      (tryMake(std::type_identity<Ts> {}), ...);
      return result;
    }

    template <typename T>
    KRYS_NODISCARD T As() const noexcept
    {
      if constexpr (PrimitiveKeyword<T>)
      {
        return T {};
      }
      else
      {
        return T {_storage.WithTag(static_cast<Tag>(_storage.Tag() - FirstTag<T>()))};
      }
    }

    template <typename TVisitor, typename T, typename... Rest>
    decltype(auto) Visit(TVisitor &visitor) const noexcept
    {
      if constexpr (sizeof...(Rest) == 0uz)
      {
        return visitor(As<T>());
      }
      else
      {
        if (HoldsAlternative<T>())
        {
          return visitor(As<T>());
        }
        return Visit<TVisitor, Rest...>(visitor);
      }
    }
  };
}

namespace krys::web::css::specified
{
  namespace detail
  {
    template <typename T, typename TBase>
    struct ParseNumericVariant;

    template <typename T, typename... Ts>
    struct ParseNumericVariant<T, NumericVariant<Ts...>> : css::detail::ParseFirstOf<T, Ts...>
    {
    };
  }

  /// @brief The `NumericVariant` a value is, or derives from.
  struct NumericVariantBaseOf
  {
    template <typename... Ts>
    KRYS_NODISCARD constexpr const NumericVariant<Ts...> &
      operator()(const NumericVariant<Ts...> &value) const noexcept
    {
      return value;
    }
  };

  /// @brief Whether @p T is a `NumericVariant`, or a class derived from one (a property's own type).
  template <typename T>
  concept NumericVariantOrDerived = HasDeducibleBase<T, NumericVariantBaseOf>;

  /// @brief The `NumericVariant` that @p T is, or derives from.
  template <NumericVariantOrDerived T>
  using NumericVariantBase = DeducedBase<T, NumericVariantBaseOf>;
}

namespace krys::web::css::traits
{
  /// @brief A `NumericVariant`, or a class derived from one, is handled as the alternative it holds, so the
  /// generic variant traits (serialisation among them) handle it.
  template <specified::NumericVariantOrDerived T>
  struct Shape<T> : VariantShape
  {
  };

  /// @brief The first alternative that the tokens start with.
  template <specified::NumericVariantOrDerived T>
  struct Parse<T> : specified::detail::ParseNumericVariant<T, specified::NumericVariantBase<T>>
  {
  };
}

namespace krys::web::css::specified
{
  template <NumericRange nR = All, NumericRange pR = nR>
  using NumberOrPercentage = NumericVariant<Number<nR>, Percentage<pR>>;
}

namespace krys
{
  template <typename... Ts>
  struct MarkableTraits<web::css::specified::NumericVariant<Ts...>>
  {
    using Value = web::css::specified::NumericVariant<Ts...>;
    using Storage = web::css::specified::NumericStorage;

    KRYS_NODISCARD static bool IsEmptyValue(const Value &value) noexcept
    {
      return value._storage.Tag() == Storage::EmptyTag;
    }

    KRYS_NODISCARD static Value EmptyValue() noexcept
    {
      return Value {Storage {Storage::EmptyTag, 0.0}};
    }
  };
}
