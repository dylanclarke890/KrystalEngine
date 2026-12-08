#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundAttachment.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::BackgroundAttachment>>;

  template Maybe<css::specified::BackgroundAttachment>
    Parse<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::BackgroundAttachment>>
    ParseList<css::specified::BackgroundAttachment>(TokenRange &, PropertyParserState &) noexcept;
}
