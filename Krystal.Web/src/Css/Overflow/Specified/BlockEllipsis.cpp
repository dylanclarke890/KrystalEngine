#include "Krystal.Web/Css/Overflow/Specified/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::BlockEllipsis>;

  template Maybe<css::specified::BlockEllipsis>
    Parse<css::specified::BlockEllipsis>(TokenRange &, PropertyParserState &) noexcept;
}
