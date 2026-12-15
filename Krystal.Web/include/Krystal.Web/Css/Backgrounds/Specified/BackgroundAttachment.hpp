#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <attachment> = scroll | fixed | local
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-attachment
  struct BackgroundAttachment : OneOf<keywords::Scroll, keywords::Fixed, keywords::Local>
  {
    using OneOf::OneOf;
  };
}
