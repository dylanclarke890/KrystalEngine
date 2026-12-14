#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // [ capitalize | uppercase | lowercase ]
  struct TextTransformCase : OneOf<keywords::Capitalize, keywords::Uppercase, keywords::Lowercase>
  {
    using OneOf::OneOf;
  };

  /// @brief `[ capitalize | uppercase | lowercase ] || full-width || full-size-kana`.
  struct TextTransformKeywords : AnyOf<TextTransformCase, keywords::FullWidth, keywords::FullSizeKana>
  {
    using AnyOf::AnyOf;
  };

  // <'text-transform'> = none | [ [ capitalize | uppercase | lowercase ] || full-width || full-size-kana ] |
  // math-auto
  // https://drafts.csswg.org/css-text-4/#propdef-text-transform
  struct TextTransform : OneOf<keywords::None, keywords::MathAuto, TextTransformKeywords>
  {
    using OneOf::OneOf;
  };
}
