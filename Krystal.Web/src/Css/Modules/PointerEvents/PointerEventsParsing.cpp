#include "Krystal.Web/Css/Modules/PointerEvents/PointerEventsParsing.hpp"
#include "Krystal.Web/Css/Modules/PointerEvents/Specified/TouchAction.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeTouchAction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::TouchAction;
    if (auto keyword =
          MetaConsumer<keywords::Auto, keywords::None, keywords::Manipulation>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, [](auto keyword) -> RefPtr<Value>
                            { return TypedValue<TouchAction>::Create(TouchAction {keyword}); });
    }

    css::specified::TouchActionKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.PanX, combination.PanY, combination.PinchZoom))
    {
      return nullptr;
    }
    return TypedValue<TouchAction>::Create(TouchAction {krys::move(combination)});
  }
}
