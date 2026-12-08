#include "Krystal.Web/Css/Tables/TablesParsing.hpp"
#include "Krystal.Web/Css/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::BorderSpacing> ConsumeBorderSpacing(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    return Parse<css::specified::BorderSpacing>(tokens, state);
  }
}
