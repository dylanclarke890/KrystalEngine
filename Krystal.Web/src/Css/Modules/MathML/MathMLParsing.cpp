#include "Krystal.Web/Css/Modules/MathML/MathMLParsing.hpp"
#include "Krystal.Web/Css/Modules/MathML/Specified/MathDepth.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeMathDepth(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::Integer;
    using css::specified::MathDepth;
    auto depth = MetaConsumer<keywords::AutoAdd, Integer<>>::Consume(
      tokens, state, {}, {}, [](auto value) -> RefPtr<Value>
      { return TypedValue<MathDepth>::Create(MathDepth {krys::move(value)}); });
    if (depth)
    {
      return *depth;
    }

    if (tokens.Peek().FunctionId() != ValueId::Add)
    {
      return nullptr;
    }
    auto tokensCopy = tokens;
    auto arguments = ConsumeFunction(tokensCopy);
    auto addend = MetaConsumer<Integer<>>::Consume(arguments, state);
    if (!addend || !arguments.IsAtEnd())
    {
      return nullptr;
    }
    tokens = tokensCopy;
    return TypedValue<MathDepth>::Create(
      MathDepth {FunctionNotation<ValueId::Add, Integer<>> {krys::move(*addend)}});
  }
}
