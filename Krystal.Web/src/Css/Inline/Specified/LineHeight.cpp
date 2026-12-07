#include "Krystal.Web/Css/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::LineHeight>;
  static_assert(SpecifiedStorage::IsInline<specified::LineHeight>);
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::LineHeight>
    ConsumeSpecified<css::specified::LineHeight>(TokenRange &, PropertyParserState &) noexcept;
}
