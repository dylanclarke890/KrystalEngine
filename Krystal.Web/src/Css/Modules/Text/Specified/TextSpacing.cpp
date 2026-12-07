#include "Krystal.Web/Css/Modules/Text/Specified/TextSpacing.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::TextSpacing>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::TextSpacing>(TokenRange &,
                                                                        PropertyParserState &) noexcept;
}
