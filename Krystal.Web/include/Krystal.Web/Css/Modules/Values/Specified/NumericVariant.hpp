#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveData.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/UnevaluatedCalc.hpp"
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

    /// @brief The tags an alternative has: one for a keyword; one for each unit, then one for `calc()`, for a
    /// number.
    template <typename T>
    KRYS_NODISCARD consteval static size_t TagCount() noexcept
    {
      if constexpr (PrimitiveKeyword<T>)
      {
        return 1uz;
      }
      else
      {
        return T::UnitTraits::Count + 1uz;
      }
    }

    template <typename T>
    KRYS_NODISCARD consteval static size_t FirstTag() noexcept
    {
      auto tag = 0uz;
      (void)((SameType<T, Ts> || ((tag += TagCount<Ts>()), false)) || ...);
      return tag;
    }

    constexpr static Tag MovedFromTag = 255u;

    static_assert((TagCount<Ts>() + ...) <= MovedFromTag, "the alternatives need more tags than there are");

    PrimitiveDataPayload _payload {0.0};
    Tag _tag;

  public:
    template <OneOf<Ts...> T>
    NumericVariant(T value) noexcept : _tag {static_cast<Tag>(FirstTag<T>())}
    {
      if constexpr (Numeric<T>)
      {
        if (auto raw = value.GetRaw())
        {
          _payload = PrimitiveDataPayload {static_cast<double>(raw->Value)};
          _tag = static_cast<Tag>(_tag + ToUnderlying(raw->Unit));
        }
        else
        {
          _payload = PrimitiveDataPayload {ShareRef(value.GetCalc()->Calc()).release()};
          _tag = static_cast<Tag>(_tag + T::UnitTraits::Count);
        }
      }
    }

    NumericVariant(const NumericVariant &other) noexcept : _payload {other._payload}, _tag {other._tag}
    {
      if (IsCalc())
      {
        UnevaluatedCalcRef(_payload.Calc);
      }
    }

    NumericVariant(NumericVariant &&other) noexcept
        : _payload {other._payload}, _tag {std::exchange(other._tag, MovedFromTag)}
    {
    }

    NumericVariant &operator=(NumericVariant other) noexcept
    {
      std::swap(_payload, other._payload);
      std::swap(_tag, other._tag);
      return *this;
    }

    ~NumericVariant() noexcept
    {
      if (IsCalc())
      {
        UnevaluatedCalcDeref(_payload.Calc);
      }
    }

    KRYS_NODISCARD bool operator==(const NumericVariant &other) const noexcept
    {
      if (_tag != other._tag)
      {
        return false;
      }
      return IsCalc() ? UnevaluatedCalcBase {*_payload.Calc}.Equal(UnevaluatedCalcBase {*other._payload.Calc})
                      : _payload.Number == other._payload.Number;
    }

    /// @brief The alternative @p T, if it's the one held; otherwise null.
    template <OneOf<Ts...> T>
    KRYS_NODISCARD Maybe<T> TryGet() const noexcept
    {
      return HoldsAlternative<T>() ? Maybe<T> {As<T>()} : null;
    }

    // MARK: Variant-Like Conformance

    template <OneOf<Ts...> T>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept
    {
      return _tag >= FirstTag<T>() && _tag < FirstTag<T>() + TagCount<T>();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      krys_debug_assert(_tag != MovedFromTag);
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      return Visit<decltype(visitor), Ts...>(visitor);
    }

  private:
    KRYS_NODISCARD bool IsCalc() const noexcept
    {
      return ((Numeric<Ts> && _tag == FirstTag<Ts>() + TagCount<Ts>() - 1uz) || ...);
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
        if (IsCalc())
        {
          return T {typename T::Calc {*_payload.Calc}};
        }
        return T {typename T::Raw {static_cast<typename T::UnitType>(_tag - FirstTag<T>()), _payload.Number}};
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

namespace krys::web::css
{
  template <typename... Ts>
  constexpr inline auto TreatAsVariantLike<css::specified::NumericVariant<Ts...>> = true;
}
