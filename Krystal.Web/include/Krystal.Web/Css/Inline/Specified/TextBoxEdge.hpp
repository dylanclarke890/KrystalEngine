#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Inline/Specified/Types/TextEdge.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-box-edge'> = auto | <text-edge>
  /// @see https://drafts.csswg.org/css-inline-3/#propdef-text-box-edge
  struct TextBoxEdge : OneOf<keywords::Auto, TextEdge>
  {
    using OneOf::OneOf;
  };
}
