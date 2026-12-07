#include "Krystal.Web/Css/PointerEvents/PointerEventsParsing.hpp"
#include "Krystal.Web/Css/PointerEvents/Specified/TouchAction.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumerDefinitions.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::TouchAction> ConsumeTouchAction(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    using css::specified::TouchAction;
    if (auto keyword =
          MetaConsumer<keywords::Auto, keywords::None, keywords::Manipulation>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword,
                            [](auto keyword) -> Maybe<TouchAction> { return TouchAction {keyword}; });
    }

    css::specified::TouchActionKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.PanX, combination.PanY, combination.PinchZoom))
    {
      return null;
    }
    return TouchAction {krys::move(combination)};
  }
}
