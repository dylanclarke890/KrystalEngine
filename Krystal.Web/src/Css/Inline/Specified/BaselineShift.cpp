#include "Krystal.Web/Css/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::BaselineShift>;

  template Maybe<css::specified::BaselineShift>
    Parse<css::specified::BaselineShift>(TokenRange &, PropertyParserState &) noexcept;
}
