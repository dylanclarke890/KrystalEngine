#include "Krystal.Web/Css/Values/Specified/StringOrAuto.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::StringOrAuto>;

  template Maybe<css::specified::StringOrAuto>
    Parse<css::specified::StringOrAuto>(TokenRange &, PropertyParserState &) noexcept;
}
