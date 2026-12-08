#include "Krystal.Web/Css/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::FontSize>;
  static_assert(SpecifiedStorage::IsInline<specified::FontSize>);

  template Maybe<css::specified::FontSize> Parse<css::specified::FontSize>(TokenRange &,
                                                                           PropertyParserState &) noexcept;
}
