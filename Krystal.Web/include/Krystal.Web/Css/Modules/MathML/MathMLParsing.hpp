#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/MathML/Specified/MathDepth.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;
}

namespace krys::web::css::parse_property
{
  // <'math-depth'> = auto-add | add(<integer>) | <integer>
  // https://w3c.github.io/mathml-core/#propdef-math-depth
  KRYS_NODISCARD Maybe<css::specified::MathDepth> ConsumeMathDepth(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept;
}
