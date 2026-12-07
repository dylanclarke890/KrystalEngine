#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::BackgroundAttachment>;
  template struct SpecifiedType<CommaSeparatedList<specified::BackgroundAttachment>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::BackgroundAttachment>
    ConsumeSpecified<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::BackgroundAttachment>>
    ConsumeSpecifiedList<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;
}
