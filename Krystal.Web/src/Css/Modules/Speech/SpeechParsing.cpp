#include "Krystal.Web/Css/Modules/Speech/SpeechParsing.hpp"
#include "Krystal.Web/Css/Modules/Speech/Specified/SpeakAs.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::SpeakAs> ConsumeSpeakAs(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::SpeakAs;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return SpeakAs {keywords::Normal {}};
    }

    css::specified::SpeakAsKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.SpellOut, combination.Digits, combination.Punctuation))
    {
      return null;
    }
    return SpeakAs {krys::move(combination)};
  }
}
