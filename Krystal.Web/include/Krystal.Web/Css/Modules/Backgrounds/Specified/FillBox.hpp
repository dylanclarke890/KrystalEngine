#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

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
  extern template struct SpecifiedType<CommaSeparatedList<specified::FillBox>>;
}
