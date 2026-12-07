#include "Krystal.Web/Css/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::Zoom>;
  static_assert(SpecifiedStorage::IsInline<specified::Zoom>);
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::Zoom> ConsumeSpecified<css::specified::Zoom>(TokenRange &,
                                                                              PropertyParserState &) noexcept;
}
