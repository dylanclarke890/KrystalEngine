#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"

namespace krys::web
{
  struct ImageNaturalDimensions;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief Where a replaced element with @p style shows something with the natural dimensions @p natural in
  /// its content box @p box: sized by its `object-fit`, and placed by its `object-position`.
  KRYS_NODISCARD RectF ObjectFitRect(const ComputedStyle &style, const RectF &box,
                                     const ImageNaturalDimensions &natural) noexcept;
}
