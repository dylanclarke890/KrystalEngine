#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <attachment> = scroll | fixed | local
  // https://drafts.csswg.org/css-backgrounds-3/#typedef-attachment
  struct BackgroundAttachment : OneOf<keywords::Scroll, keywords::Fixed, keywords::Local>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::BackgroundAttachment> = true;
}
