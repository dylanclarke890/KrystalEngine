#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief The box of `background-origin`, `background-clip`, `mask-origin` and `mask-clip`. They share a
  /// type because the shorthands' one box sets both the origin and the clip.
  // <visual-box> | border-area | text | no-clip
  using FillBox = Variant<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox,
                          keywords::BorderArea, keywords::Text, keywords::NoClip>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::FillBox> = true;

  // Instantiated in FillBox.cpp.
  extern template class TypedValue<specified::FillBox>;
  extern template class TypedValue<CommaSeparatedList<specified::FillBox>>;
}
