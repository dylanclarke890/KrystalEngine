#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::Number<>>;
  template struct SpecifiedType<specified::Number<NonNegative>>;
  template struct SpecifiedType<specified::Integer<>>;
  template struct SpecifiedType<specified::CountOrAuto>;
  template struct SpecifiedType<specified::Length<>>;
  template struct SpecifiedType<specified::Length<NonNegative>>;
  template struct SpecifiedType<specified::LengthOrAuto>;
  template struct SpecifiedType<specified::LengthOrNone>;
  template struct SpecifiedType<specified::LengthPercentage<>>;
  template struct SpecifiedType<specified::LengthPercentage<NonNegative>>;
  template struct SpecifiedType<specified::LengthPercentage<NonNegativeUnzoomed>>;
  template struct SpecifiedType<specified::LengthPercentageOrAuto<AllUnzoomed>>;
  template struct SpecifiedType<specified::LengthPercentageOrAuto<NonNegative>>;
  template struct SpecifiedType<CommaSeparatedList<specified::Time<>>>;
  template struct SpecifiedType<CommaSeparatedList<specified::Time<NonNegative>>>;
}

namespace krys::web::css::parse_property
{
  using namespace specified;

  template Maybe<Number<>> ConsumeSpecified<Number<>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<Number<NonNegative>> ConsumeSpecified<Number<NonNegative>>(TokenRange &,
                                                                            PropertyParserState &) noexcept;
  template Maybe<Integer<>> ConsumeSpecified<Integer<>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<CountOrAuto> ConsumeSpecified<CountOrAuto>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<Length<>> ConsumeSpecified<Length<>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<Length<NonNegative>> ConsumeSpecified<Length<NonNegative>>(TokenRange &,
                                                                            PropertyParserState &) noexcept;
  template Maybe<LengthOrAuto> ConsumeSpecified<LengthOrAuto>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<LengthOrNone> ConsumeSpecified<LengthOrNone>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<LengthPercentage<>> ConsumeSpecified<LengthPercentage<>>(TokenRange &,
                                                                          PropertyParserState &) noexcept;
  template Maybe<LengthPercentage<NonNegative>>
    ConsumeSpecified<LengthPercentage<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<LengthPercentage<NonNegativeUnzoomed>>
    ConsumeSpecified<LengthPercentage<NonNegativeUnzoomed>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<LengthPercentageOrAuto<AllUnzoomed>>
    ConsumeSpecified<LengthPercentageOrAuto<AllUnzoomed>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<LengthPercentageOrAuto<NonNegative>>
    ConsumeSpecified<LengthPercentageOrAuto<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<Time<>> ConsumeSpecified<Time<>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<Time<NonNegative>> ConsumeSpecified<Time<NonNegative>>(TokenRange &,
                                                                        PropertyParserState &) noexcept;
  template Maybe<CommaSeparatedList<Time<>>> ConsumeSpecifiedList<Time<>>(TokenRange &,
                                                                          PropertyParserState &) noexcept;
  template Maybe<CommaSeparatedList<Time<NonNegative>>>
    ConsumeSpecifiedList<Time<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
}
