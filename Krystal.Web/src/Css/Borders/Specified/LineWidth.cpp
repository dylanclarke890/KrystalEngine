#include "Krystal.Web/Css/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::LineWidth>;

  template Maybe<css::specified::LineWidth> Parse<css::specified::LineWidth>(TokenRange &,
                                                                             PropertyParserState &) noexcept;
}
