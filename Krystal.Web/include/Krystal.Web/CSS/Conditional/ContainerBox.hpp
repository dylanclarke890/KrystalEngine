#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class ComputedStyle;

  /// @brief The principal box of a query container, as it was last laid out.
  struct ContainerBox
  {
    /// @brief Its content box's size, zoomed as its style is.
    LayoutSize ContentSize;
    const ComputedStyle *Style;
  };

  /// @brief The box of @p container that size queries can be asked of, or null if it has none that's laid
  /// out, or whose contents could change its size.
  /// @see https://drafts.csswg.org/css-conditional-5/#size-container
  KRYS_NODISCARD Maybe<ContainerBox> ContainerBoxOf(const Element &container) noexcept;
}
