#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::ScrollTimelineAxis>>;

  template Maybe<css::specified::ScrollTimelineAxis>
    Parse<css::specified::ScrollTimelineAxis>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::ScrollTimelineAxis>>
    ParseList<css::specified::ScrollTimelineAxis>(TokenRange &, PropertyParserState &) noexcept;
}
