#pragma once

#include "Krystal.Web/CSS/Text/Specified/Types/TextTransformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-transform'> = none | [ [ capitalize | uppercase | lowercase ] || full-width || full-size-kana ] | math-auto
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-transform
  // FIXME: Support css-text-4's word-space-transform.
  struct TextTransform : OneOf<keywords::None, keywords::MathAuto, TextTransformKeywords>
  {
    using OneOf::OneOf;
  };
}
