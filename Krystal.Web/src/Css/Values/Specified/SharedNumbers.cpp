#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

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

  template Maybe<specified::Number<>> Parse<specified::Number<>>(TokenRange &,
                                                                 PropertyParserState &) noexcept;
  template Maybe<specified::Number<NonNegative>>
    Parse<specified::Number<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::Integer<>> Parse<specified::Integer<>>(TokenRange &,
                                                                   PropertyParserState &) noexcept;
  template Maybe<specified::CountOrAuto> Parse<specified::CountOrAuto>(TokenRange &,
                                                                       PropertyParserState &) noexcept;
  template Maybe<specified::Length<>> Parse<specified::Length<>>(TokenRange &,
                                                                 PropertyParserState &) noexcept;
  template Maybe<specified::Length<NonNegative>>
    Parse<specified::Length<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::LengthOrAuto> Parse<specified::LengthOrAuto>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
  template Maybe<specified::LengthOrNone> Parse<specified::LengthOrNone>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
  template Maybe<specified::LengthPercentage<>>
    Parse<specified::LengthPercentage<>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::LengthPercentage<NonNegative>>
    Parse<specified::LengthPercentage<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::LengthPercentage<NonNegativeUnzoomed>>
    Parse<specified::LengthPercentage<NonNegativeUnzoomed>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::LengthPercentageOrAuto<AllUnzoomed>>
    Parse<specified::LengthPercentageOrAuto<AllUnzoomed>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::LengthPercentageOrAuto<NonNegative>>
    Parse<specified::LengthPercentageOrAuto<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::Time<>> Parse<specified::Time<>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<specified::Time<NonNegative>>
    Parse<specified::Time<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<CommaSeparatedList<specified::Time<>>>
    ParseList<specified::Time<>>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<CommaSeparatedList<specified::Time<NonNegative>>>
    ParseList<specified::Time<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
}
