#include "Krystal.Web/Css/Modules/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::BackgroundBlendMode>;
  template class TypedValue<CommaSeparatedList<specified::BackgroundBlendMode>>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::BackgroundBlendMode>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::BackgroundBlendMode>(TokenRange &, PropertyParserState &) noexcept;
}
