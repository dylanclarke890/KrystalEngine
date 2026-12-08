#include "Krystal.Web/Css/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::BackgroundBlendMode>>;

  template Maybe<css::specified::BackgroundBlendMode>
    Parse<css::specified::BackgroundBlendMode>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::BackgroundBlendMode>>
    ParseList<css::specified::BackgroundBlendMode>(TokenRange &, PropertyParserState &) noexcept;
}
