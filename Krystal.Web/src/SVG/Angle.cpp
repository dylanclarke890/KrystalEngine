#include "Krystal.Web/SVG/Angle.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/ParseString.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitTraits.hpp"

namespace krys::web::svg
{
  Maybe<Angle> Angle::Parse(DOMStringView string) noexcept
  {
    css::ParserContext context {css::ParserMode::SVGAttribute};
    if (auto number = css::ParseString<css::specified::Number<>>(string, context))
    {
      auto literal = number->GetLiteral();
      return literal ? Maybe<Angle> {Angle {ClampTo<float>(literal->Value)}} : null;
    }
    if (auto angle = css::ParseString<css::specified::Angle<>>(string, context))
    {
      auto literal = angle->GetLiteral();
      return literal ? Maybe<Angle> {Angle {ClampTo<float>(literal->Value), literal->Unit}} : null;
    }
    return null;
  }

  Angle Angle::FromDegrees(float degrees, Maybe<css::AngleUnit> unit) noexcept
  {
    if (!unit)
    {
      return Angle {degrees};
    }
    switch (*unit)
    {
      case css::AngleUnit::Deg:  return {degrees, *unit};
      case css::AngleUnit::Rad:  return {deg2rad(degrees), *unit};
      case css::AngleUnit::Grad: return {deg2grad(degrees), *unit};
      case css::AngleUnit::Turn: return {deg2turn(degrees), *unit};
    }
    krys_unreachable();
  }

  float Angle::Degrees() const noexcept
  {
    if (!_unit)
    {
      return _factor;
    }
    switch (*_unit)
    {
      case css::AngleUnit::Deg:  return _factor;
      case css::AngleUnit::Rad:  return rad2deg(_factor);
      case css::AngleUnit::Grad: return grad2deg(_factor);
      case css::AngleUnit::Turn: return turn2deg(_factor);
    }
    krys_unreachable();
  }

  DOMString Angle::ToString() const noexcept
  {
    return css::FormatCSSNumberValue(
      css::SerialisableNumber {_factor, _unit ? css::UnitString(*_unit) : utf8_stringview {}});
  }
}
