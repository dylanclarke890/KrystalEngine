#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/DescriptorId.hpp"
#include <tuple>

namespace krys::web::css
{
  /// @brief Parses @p tokens as the value of @p id, setting it in @p descriptors (a struct of
  /// `Descriptors.hpp`) but leaving their order.
  /// @return Whether it parsed; if not, nothing changes.
  template <typename TDescriptors>
  KRYS_NODISCARD bool ParseDescriptor(TDescriptors &descriptors, DescriptorId id, TokenRange tokens,
                                      const ParserContext &context) noexcept
  {
    tokens.DiscardWhitespace();
    tokens.DiscardTrailingWhitespace();
    PropertyParserState state {.Context = context, .CurrentRule = TDescriptors::Rule};
    return descriptors.Parse(id, tokens, state);
  }

  /// @brief As above, for @p text.
  template <typename TDescriptors>
  KRYS_NODISCARD bool ParseDescriptor(TDescriptors &descriptors, DescriptorId id, CSSOMStringView text,
                                      const ParserContext &context) noexcept
  {
    InputStream inputStream {text};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    return ParseDescriptor(descriptors, id, tokenizer.Tokens(), context);
  }
}
