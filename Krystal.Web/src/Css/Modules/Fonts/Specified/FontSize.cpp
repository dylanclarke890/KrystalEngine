#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::FontSize>;
  static_assert(SpecifiedStorage::IsInline<specified::FontSize>);
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::FontSize>
    ConsumeSpecified<css::specified::FontSize>(TokenRange &, PropertyParserState &) noexcept;
}
