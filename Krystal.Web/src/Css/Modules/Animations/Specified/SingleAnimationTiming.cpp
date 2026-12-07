#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTiming.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::SingleAnimationDuration>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationDuration>>;
  template struct SpecifiedType<specified::SingleAnimationIterationCount>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationIterationCount>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::SingleAnimationDuration>
    ConsumeSpecified<css::specified::SingleAnimationDuration>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationIterationCount>
    ConsumeSpecified<css::specified::SingleAnimationIterationCount>(TokenRange &,
                                                                    PropertyParserState &) noexcept;
  template Maybe<CommaSeparatedList<css::specified::SingleAnimationDuration>>
    ConsumeSpecifiedList<css::specified::SingleAnimationDuration>(TokenRange &,
                                                                  PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationIterationCount>>
    ConsumeSpecifiedList<css::specified::SingleAnimationIterationCount>(TokenRange &,
                                                                        PropertyParserState &) noexcept;
}
