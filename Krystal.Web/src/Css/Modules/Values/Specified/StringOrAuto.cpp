#include "Krystal.Web/Css/Modules/Values/Specified/StringOrAuto.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::StringOrAuto>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::StringOrAuto>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
}
