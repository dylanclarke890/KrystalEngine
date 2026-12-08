#include "Krystal.Web/Css/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::HyphenateLimitChars>;
  template struct SpecifiedType<specified::HyphenateLimitLines>;

  template Maybe<css::specified::HyphenateLimitLines>
    Parse<css::specified::HyphenateLimitLines>(TokenRange &, PropertyParserState &) noexcept;
}
