#include "Krystal.Web/Css/Modules/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::StrokeWidth>;
  template class TypedValue<specified::StrokeDashoffset>;
  template class TypedValue<specified::StrokeDasharray>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::StrokeWidth>
    ConsumeSpecified<css::specified::StrokeWidth>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::StrokeDashoffset>
    ConsumeSpecified<css::specified::StrokeDashoffset>(TokenRange &, PropertyParserState &) noexcept;
}
