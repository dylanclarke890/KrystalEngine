#include "Krystal.Web/Css/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::FontWeight>;
  static_assert(SpecifiedStorage::IsInline<specified::FontWeight>);

  template Maybe<css::specified::FontWeight>
    Parse<css::specified::FontWeight>(TokenRange &, PropertyParserState &) noexcept;
}
