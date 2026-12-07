#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ScrollTimelineAxis>;
  template struct SpecifiedType<CommaSeparatedList<specified::ScrollTimelineAxis>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::ScrollTimelineAxis>
    ConsumeSpecified<css::specified::ScrollTimelineAxis>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::ScrollTimelineAxis>>
    ConsumeSpecifiedList<css::specified::ScrollTimelineAxis>(TokenRange &, PropertyParserState &) noexcept;
}
