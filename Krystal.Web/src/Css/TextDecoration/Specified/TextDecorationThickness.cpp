#include "Krystal.Web/Css/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TextDecorationThickness>;

  template Maybe<css::specified::TextDecorationThickness>
    Parse<css::specified::TextDecorationThickness>(TokenRange &, PropertyParserState &) noexcept;
}
