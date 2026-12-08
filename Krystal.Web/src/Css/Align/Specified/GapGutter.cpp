#include "Krystal.Web/Css/Align/Specified/GapGutter.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::GapGutter>;

  template Maybe<css::specified::GapGutter> Parse<css::specified::GapGutter>(TokenRange &,
                                                                             PropertyParserState &) noexcept;
}
