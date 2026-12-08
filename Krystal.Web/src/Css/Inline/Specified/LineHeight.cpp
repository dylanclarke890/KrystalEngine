#include "Krystal.Web/Css/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::LineHeight>;
  static_assert(SpecifiedStorage::IsInline<specified::LineHeight>);

  template Maybe<css::specified::LineHeight>
    Parse<css::specified::LineHeight>(TokenRange &, PropertyParserState &) noexcept;
}
