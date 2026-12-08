#include "Krystal.Web/Css/Text/Specified/TabSize.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TabSize>;
  static_assert(SpecifiedStorage::IsInline<specified::TabSize>);

  template Maybe<css::specified::TabSize> Parse<css::specified::TabSize>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
}
