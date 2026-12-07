#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::BackgroundAttachment>;
  template class TypedValue<CommaSeparatedList<specified::BackgroundAttachment>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::BackgroundAttachment>
    ConsumeSpecified<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::BackgroundAttachment>>
    ConsumeSpecifiedList<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;
}
