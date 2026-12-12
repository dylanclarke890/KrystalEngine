#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <masking-mode> = alpha | luminance | match-source
  // https://drafts.csswg.org/css-masking-1/#typedef-masking-mode
  using MaskMode = Variant<keywords::Alpha, keywords::Luminance, keywords::MatchSource>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::MaskMode> = true;
}
