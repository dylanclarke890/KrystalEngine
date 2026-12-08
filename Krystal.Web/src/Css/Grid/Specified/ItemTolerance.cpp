#include "Krystal.Web/Css/Grid/Specified/ItemTolerance.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ItemTolerance>;

  template Maybe<css::specified::ItemTolerance>
    Parse<css::specified::ItemTolerance>(TokenRange &, PropertyParserState &) noexcept;
}
