#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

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
