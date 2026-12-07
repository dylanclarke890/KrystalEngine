#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::BackgroundAttachment>;
  template class TypedValue<CommaSeparatedList<specified::BackgroundAttachment>>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;
}
