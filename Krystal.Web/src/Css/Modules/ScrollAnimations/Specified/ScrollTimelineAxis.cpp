#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::ScrollTimelineAxis>;
  template class TypedValue<CommaSeparatedList<specified::ScrollTimelineAxis>>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::ScrollTimelineAxis>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::ScrollTimelineAxis>(TokenRange &, PropertyParserState &) noexcept;
}
