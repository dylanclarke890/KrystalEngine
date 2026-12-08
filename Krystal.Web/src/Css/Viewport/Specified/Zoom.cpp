#include "Krystal.Web/Css/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::Zoom>;
  static_assert(SpecifiedStorage::IsInline<specified::Zoom>);

  template Maybe<css::specified::Zoom> Parse<css::specified::Zoom>(TokenRange &,
                                                                   PropertyParserState &) noexcept;
}
