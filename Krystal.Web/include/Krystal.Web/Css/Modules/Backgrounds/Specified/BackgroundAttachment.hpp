#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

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

  // Instantiated in BackgroundAttachment.cpp.
  extern template class TypedValue<specified::BackgroundAttachment>;
  extern template class TypedValue<CommaSeparatedList<specified::BackgroundAttachment>>;
}
