#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'resize'> = none | both | horizontal | vertical | block | inline
  // https://drafts.csswg.org/css-ui-4/#propdef-resize
  using Resize = Variant<keywords::None, keywords::Both, keywords::Horizontal, keywords::Vertical,
                         keywords::Block, keywords::Inline, keywords::InternalTextareaAuto>;
}
