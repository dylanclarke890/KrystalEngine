#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::StrokeWidth>;
  static_assert(SpecifiedStorage::IsInline<specified::StrokeWidth>);
  template struct SpecifiedType<specified::StrokeDashoffset>;
  static_assert(SpecifiedStorage::IsInline<specified::StrokeDashoffset>);
  template struct SpecifiedType<specified::StrokeDasharray>;

  template Maybe<css::specified::StrokeWidth>
    Parse<css::specified::StrokeWidth>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::StrokeDashoffset>
    Parse<css::specified::StrokeDashoffset>(TokenRange &, PropertyParserState &) noexcept;
}
