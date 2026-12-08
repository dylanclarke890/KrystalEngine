#include "Krystal.Web/Css/MathML/MathMLParsing.hpp"
#include "Krystal.Web/Css/MathML/Specified/MathDepth.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::MathDepth> ConsumeMathDepth(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::Integer;
    using css::specified::MathDepth;
    if (auto depth = Parse<keywords::AutoAdd, Integer<>>(tokens, state))
    {
      return krys::SwitchOn(*depth, [](const auto &value) { return MathDepth {value}; });
    }

    if (tokens.Peek().FunctionId() != ValueId::Add)
    {
      return null;
    }
    auto tokensCopy = tokens;
    auto arguments = ConsumeFunction(tokensCopy);
    auto addend = Parse<Integer<>>(arguments, state);
    if (!addend || !arguments.IsAtEnd())
    {
      return null;
    }
    tokens = tokensCopy;
    return MathDepth {FunctionNotation<ValueId::Add, Integer<>> {krys::move(*addend)}};
  }
}
