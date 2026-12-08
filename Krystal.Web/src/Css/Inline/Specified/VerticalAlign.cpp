#include "Krystal.Web/Css/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::VerticalAlign>;

  template Maybe<css::specified::VerticalAlign>
    Parse<css::specified::VerticalAlign>(TokenRange &, PropertyParserState &) noexcept;
}
