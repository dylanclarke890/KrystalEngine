#include "Krystal.Web/Css/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::Number<>>;
  template struct SpecifiedType<specified::Number<NonNegative>>;
  template struct SpecifiedType<specified::Integer<>>;
  template struct SpecifiedType<CommaSeparatedList<specified::Time<>>>;
  template struct SpecifiedType<CommaSeparatedList<specified::Time<NonNegative>>>;
  template struct SpecifiedType<specified::CountOrAuto>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::Number<>>
    ConsumeSpecified<css::specified::Number<>>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::Number<NonNegative>>
    ConsumeSpecified<css::specified::Number<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::Integer<>>
    ConsumeSpecified<css::specified::Integer<>>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::Time<>>
    ConsumeSpecified<css::specified::Time<>>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::Time<NonNegative>>
    ConsumeSpecified<css::specified::Time<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::CountOrAuto>
    ConsumeSpecified<css::specified::CountOrAuto>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<CommaSeparatedList<css::specified::Time<>>>
    ConsumeSpecifiedList<css::specified::Time<>>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::Time<NonNegative>>>
    ConsumeSpecifiedList<css::specified::Time<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
}
