#include "Krystal.Web/Css/Modules/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::StrokeWidth>;
  static_assert(SpecifiedStorage::IsInline<specified::StrokeWidth>);
  template struct SpecifiedType<specified::StrokeDashoffset>;
  static_assert(SpecifiedStorage::IsInline<specified::StrokeDashoffset>);
  template struct SpecifiedType<specified::StrokeDasharray>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::StrokeWidth>
    ConsumeSpecified<css::specified::StrokeWidth>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::StrokeDashoffset>
    ConsumeSpecified<css::specified::StrokeDashoffset>(TokenRange &, PropertyParserState &) noexcept;
}
