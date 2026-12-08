#include "Krystal.Web/Css/Overflow/Specified/MaximumLines.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::MaximumLines>;

  template Maybe<css::specified::MaximumLines>
    Parse<css::specified::MaximumLines>(TokenRange &, PropertyParserState &) noexcept;
}
