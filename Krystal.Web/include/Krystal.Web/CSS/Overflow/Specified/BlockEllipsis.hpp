#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'block-ellipsis'> = none | auto | <string>
  /// @see https://drafts.csswg.org/css-overflow-4/#propdef-block-ellipsis
  // FIXME: Follow the draft's `no-ellipsis | ellipsis | <string>`, whose initial value is `no-ellipsis`.
  struct BlockEllipsis : OneOf<keywords::None, keywords::Auto, CSSOMStringAtom>
  {
    using OneOf::OneOf;
  };
}
