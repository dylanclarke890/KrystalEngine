#include "Krystal.Web/Css/Modules/Tables/TablesParsing.hpp"
#include "Krystal.Web/Css/Modules/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Pairs.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::BorderSpacing> ConsumeBorderSpacing(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    auto spacing = ConsumeOneOrTwo<css::specified::BorderSpacing, css::specified::BorderSpacing::value_type>(
      tokens, state);
    if (!spacing)
    {
      return null;
    }
    return krys::move(*spacing);
  }
}
