#include "Krystal.Web/Css/Modules/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::StrokeWidth>;
  template class TypedValue<specified::StrokeDashoffset>;
  template class TypedValue<specified::StrokeDasharray>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::StrokeWidth>(TokenRange &,
                                                                        PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::StrokeDashoffset>(TokenRange &,
                                                                             PropertyParserState &) noexcept;
}
