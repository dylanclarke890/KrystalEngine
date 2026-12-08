#include "Krystal.Web/Css/MathML/MathMLParsing.hpp"
#include "Krystal.Web/Css/MathML/Specified/MathDepth.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::MathDepth> ConsumeMathDepth(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::Integer;
    using css::specified::MathDepth;
    if (auto depth = ConsumeSpecified<keywords::AutoAdd, Integer<>>(tokens, state))
    {
      return krys::SwitchOn(*depth, [](const auto &value) { return MathDepth {value}; });
    }

    if (tokens.Peek().FunctionId() != ValueId::Add)
    {
      return null;
    }
    auto tokensCopy = tokens;
    auto arguments = ConsumeFunction(tokensCopy);
    auto addend = ConsumeSpecified<Integer<>>(arguments, state);
    if (!addend || !arguments.IsAtEnd())
    {
      return null;
    }
    tokens = tokensCopy;
    return MathDepth {FunctionNotation<ValueId::Add, Integer<>> {krys::move(*addend)}};
  }
}
