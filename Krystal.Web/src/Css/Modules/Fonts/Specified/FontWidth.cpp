#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::FontWidth>;
  static_assert(SpecifiedStorage::IsInline<specified::FontWidth>);
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::FontWidth>
    ConsumeSpecified<css::specified::FontWidth>(TokenRange &, PropertyParserState &) noexcept;
}
