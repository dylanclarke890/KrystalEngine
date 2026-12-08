#include "Krystal.Web/Css/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::FontWidth>;
  static_assert(SpecifiedStorage::IsInline<specified::FontWidth>);

  template Maybe<css::specified::FontWidth> Parse<css::specified::FontWidth>(TokenRange &,
                                                                             PropertyParserState &) noexcept;
}
