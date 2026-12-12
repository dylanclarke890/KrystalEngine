#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <attachment> = scroll | fixed | local
  // https://drafts.csswg.org/css-backgrounds-3/#typedef-attachment
  using BackgroundAttachment = Variant<keywords::Scroll, keywords::Fixed, keywords::Local>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::BackgroundAttachment> = true;
}
