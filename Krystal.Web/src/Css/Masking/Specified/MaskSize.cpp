#include "Krystal.Web/Css/Masking/Specified/MaskSize.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::MaskSize>
    Parse<specified::MaskSize>::operator()(TokenRange &tokens, PropertyParserState &state,
                                           const NumberParsingOptions &options) noexcept
  {
    auto size = css::Parse<decltype(specified::MaskSize::Value)>(tokens, state, options);
    return size ? Maybe<specified::MaskSize> {specified::MaskSize {{krys::move(*size)}}} : null;
  }
}
