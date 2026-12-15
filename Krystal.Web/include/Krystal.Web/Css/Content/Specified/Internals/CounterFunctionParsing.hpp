#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <tuple>

namespace krys::web::css::specified::detail
{
  /// @brief @p T parsed as the function it derives from, without its counter style, parameter @p TStyle,
  /// when that's the default (`decimal`).
  template <typename T, size_t TStyle>
  KRYS_NODISCARD Maybe<T>
    ParseCounterFunctionWithoutDefaultStyle(TokenRange &tokens, PropertyParserState &state,
                                            const NumberParsingOptions &options) noexcept
  {
    auto function = css::Parse<FunctionBase<T>>(tokens, state, options);
    if (!function)
    {
      return null;
    }
    auto &style = std::get<TStyle>(*function->Parameters);
    if (style && style->Value == ToString(KeywordId::Decimal))
    {
      style = null;
    }
    return T {krys::move(*function)};
  }
}
