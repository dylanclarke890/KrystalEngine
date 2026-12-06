#include "Krystal.Web/Css/Modules/Speech/SpeechParsing.hpp"
#include "Krystal.Web/Css/Modules/Speech/Specified/SpeakAs.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeSpeakAs(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::SpeakAs;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return TypedValue<SpeakAs>::Create(SpeakAs {keywords::Normal {}});
    }

    css::specified::SpeakAsKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.SpellOut, combination.Digits, combination.Punctuation))
    {
      return nullptr;
    }
    return TypedValue<SpeakAs>::Create(SpeakAs {krys::move(combination)});
  }
}
