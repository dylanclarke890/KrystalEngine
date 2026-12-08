#include "Krystal.Web/Css/Text/Specified/TextSpacing.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TextSpacing>;

  template Maybe<css::specified::TextSpacing>
    Parse<css::specified::TextSpacing>(TokenRange &, PropertyParserState &) noexcept;
}
