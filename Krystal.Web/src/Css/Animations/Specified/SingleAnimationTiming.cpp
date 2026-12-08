#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTiming.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationDuration>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationIterationCount>>;

  template Maybe<css::specified::SingleAnimationDuration>
    Parse<css::specified::SingleAnimationDuration>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationIterationCount>
    Parse<css::specified::SingleAnimationIterationCount>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<CommaSeparatedList<css::specified::SingleAnimationDuration>>
    ParseList<css::specified::SingleAnimationDuration>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationIterationCount>>
    ParseList<css::specified::SingleAnimationIterationCount>(TokenRange &, PropertyParserState &) noexcept;
}
