#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Box/Specified/Types/LayoutBox.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ <basic-shape> || <shape-box> ]`, where `<shape-box>` is a `<layout-box>`: at least one is set.
  /// A `margin-box` beside a shape is left out, as it's the default.
  struct ShapeOutsideShapeAndBox : AnyOf<BasicShape, LayoutBox>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD const Maybe<BasicShape> &Shape() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<LayoutBox> &Box() const noexcept
    {
      return Get<1>();
    }
  };
}
