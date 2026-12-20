#include "Krystal.Web/SVG/Length.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/ParseString.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConversion.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/CSS/Viewport/ZoomPrimitives.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web::svg
{
  namespace
  {
    /// @brief @p value as a float, with what's beyond a float's range at its ends.
    KRYS_NODISCARD float ClampedToFloat(double value) noexcept
    {
      return ClampTo<float>(value);
    }

    /// @brief What a `calc()` resolves to in @p context: the number it is, or user units with its
    /// percentages of @p percentageBasis.
    template <typename TCalc>
    KRYS_NODISCARD Maybe<float> ResolveCalcInSVGLengthContext(const TCalc &calc, const LengthContext &context,
                                                              LengthDirection direction) noexcept
    {
      auto conversionData = context.ConversionData();
      if (!conversionData)
      {
        return null;
      }
      auto computed = calc.Calc().CreateCalculationValue(*conversionData);
      return ClampedToFloat(
        computed->Evaluate(context.PercentageBasis(direction).value_or(0), css::ZoomFactor {1.0f, 1.0f}));
    }
  }

  Length::Length(LengthDirection direction) noexcept : _direction(direction)
  {
  }

  Length::Length(LengthDirection direction, DOMStringView string) noexcept : _direction(direction)
  {
    if (auto parsed = Parse(direction, string))
    {
      *this = krys::move(*parsed);
    }
  }

  Length::Length(LengthDirection direction, float number) noexcept
      : _value(Number {number}), _direction(direction)
  {
  }

  Length::Length(LengthDirection direction, float factor, css::LengthPercentageUnit unit) noexcept
      : _value(LengthPercentage {unit, factor}), _direction(direction)
  {
  }

  Maybe<Length> Length::Parse(LengthDirection direction, DOMStringView string) noexcept
  {
    // A number beyond a float's range is clamped to it, as CSS clamps values its implementation can't hold.
    css::ParserContext context {css::ParserMode::SVGAttribute};
    if (auto number = css::ParseString<Number>(string, context))
    {
      Length length {direction};
      if (auto literal = number->GetLiteral())
      {
        length._value = Number {ClampedToFloat(literal->Value)};
      }
      else
      {
        length._value = krys::move(*number);
      }
      return length;
    }
    if (auto lengthPercentage = css::ParseString<LengthPercentage>(string, context))
    {
      Length length {direction};
      if (auto literal = lengthPercentage->GetLiteral())
      {
        length._value = LengthPercentage {literal->Unit, ClampedToFloat(literal->Value)};
      }
      else
      {
        length._value = krys::move(*lengthPercentage);
      }
      return length;
    }
    return null;
  }

  Length Length::FromAttribute(LengthDirection direction, DOMStringView string,
                               NegativeLengths negativeLengths, Maybe<DOMStringView> fallback) noexcept
  {
    auto length = string.data() ? Parse(direction, string) : null;
    bool isUsable = length && (negativeLengths == NegativeLengths::Allow || length->Factor() >= 0);
    if (isUsable)
    {
      return *length;
    }
    if (fallback)
    {
      return Length {direction, *fallback};
    }
    return length.value_or(Length {direction});
  }

  Maybe<Length> Length::FromUserUnits(const LengthContext &context, LengthDirection direction,
                                      float userUnits, Maybe<css::LengthPercentageUnit> unit) noexcept
  {
    if (!unit)
    {
      return Length {direction, userUnits};
    }
    auto perUnit = context.UserUnitsPer(*unit, direction);
    if (!perUnit || !*perUnit)
    {
      return null;
    }
    return Length {direction, userUnits / *perUnit, *unit};
  }

  bool Length::IsPercentage() const noexcept
  {
    return Unit() == css::LengthPercentageUnit::Percentage;
  }

  bool Length::IsCalc() const noexcept
  {
    return krys::SwitchOn(_value, [](const auto &value) { return value.IsCalc(); });
  }

  Maybe<css::LengthPercentageUnit> Length::Unit() const noexcept
  {
    auto *lengthPercentage = std::get_if<LengthPercentage>(&_value);
    if (!lengthPercentage)
    {
      return null;
    }
    auto literal = lengthPercentage->GetLiteral();
    return literal ? Maybe<css::LengthPercentageUnit> {literal->Unit} : null;
  }

  bool Length::IsZero() const noexcept
  {
    return krys::SwitchOn(_value, [](const auto &value) { return value.IsKnownZero(); });
  }

  bool Length::IsRelative() const noexcept
  {
    if (IsCalc())
    {
      return !IsNumber();
    }
    auto unit = Unit();
    if (!unit)
    {
      return false;
    }
    if (*unit == css::LengthPercentageUnit::Percentage)
    {
      return true;
    }
    auto lengthUnit = css::ToUnit<css::LengthUnit>(css::ToUnitType(*unit));
    return lengthUnit && css::ConversionToCanonicalUnitRequiresConversionData(*lengthUnit);
  }

  float Length::Factor() const noexcept
  {
    return krys::SwitchOn(_value,
                          [](const auto &value)
                          {
                            auto literal = value.GetLiteral();
                            return literal ? ClampedToFloat(literal->Value) : 0.f;
                          });
  }

  void Length::SetFactor(float factor) noexcept
  {
    if (auto unit = Unit())
    {
      _value = LengthPercentage {*unit, factor};
      return;
    }
    _value = Number {factor};
  }

  Maybe<float> Length::ToUserUnits(const LengthContext &context) const noexcept
  {
    return krys::SwitchOn(_value,
                          [&](const auto &value) -> Maybe<float>
                          {
                            if (auto calc = value.GetCalc())
                            {
                              return ResolveCalcInSVGLengthContext(*calc, context, _direction);
                            }
                            auto literal = *value.GetLiteral();
                            if constexpr (SameType<remove_cvref_t<decltype(value)>, Number>)
                            {
                              return ClampedToFloat(literal.Value);
                            }
                            else
                            {
                              auto perUnit = context.UserUnitsPer(literal.Unit, _direction);
                              return perUnit ? Maybe<float> {ClampedToFloat(literal.Value * *perUnit)} : null;
                            }
                          });
  }

  bool Length::SetUserUnits(const LengthContext &context, float userUnits) noexcept
  {
    auto length = FromUserUnits(context, _direction, userUnits, Unit());
    if (!length)
    {
      return false;
    }
    *this = krys::move(*length);
    return true;
  }

  float Length::Fraction() const noexcept
  {
    return IsPercentage() ? Factor() / 100 : Factor();
  }

  DOMString Length::ToString() const noexcept
  {
    return krys::SwitchOn(_value,
                          [](const auto &value) -> DOMString
                          {
                            auto literal = value.GetLiteral();
                            if (!literal)
                            {
                              return DOMString {css::Serialise(value)};
                            }
                            return css::FormatCSSNumberValue(css::SerialisableNumber {
                              ClampedToFloat(literal->Value), css::UnitString(literal->Unit)});
                          });
  }
}
