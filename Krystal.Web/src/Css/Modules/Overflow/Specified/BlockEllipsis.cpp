#include "Krystal.Web/Css/Modules/Overflow/Specified/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::BlockEllipsis>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::BlockEllipsis>(TokenRange &,
                                                                          PropertyParserState &) noexcept;
}
