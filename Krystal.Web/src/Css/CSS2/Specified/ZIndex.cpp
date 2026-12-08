#include "Krystal.Web/Css/CSS2/Specified/ZIndex.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ZIndex>;

  template Maybe<css::specified::ZIndex> Parse<css::specified::ZIndex>(TokenRange &,
                                                                       PropertyParserState &) noexcept;
}
