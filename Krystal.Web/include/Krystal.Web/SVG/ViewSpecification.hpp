#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"

namespace krys::web::svg
{
  /// @brief The view of an `<svg>` given by an SVG view specification (`svgView(...)`) or a `<view>`: each
  /// parameter it has overrides the `<svg>`'s, and the rest are the `<svg>`'s own.
  /// @see https://svgwg.org/svg2-draft/linking.html#SVGFragmentIdentifiersDefinitions
  struct ViewSpecification
  {
    Maybe<RectF> ViewBox;
    Maybe<svg::PreserveAspectRatio> PreserveAspectRatio;
    /// @brief Applied after the view box's transform.
    Maybe<AffineTransform> Transform;

    /// @brief Parses an SVG view specification: `svgView(` then `viewBox(...)`, `preserveAspectRatio(...)`
    /// and `transform(...)` in any order, each at most once and separated by `;`, then `)`.
    /// @note The deprecated `zoomAndPan(...)` is parsed and ignored.
    KRYS_NODISCARD static Maybe<ViewSpecification> Parse(DOMStringView fragment) noexcept;

    KRYS_NODISCARD bool operator==(const ViewSpecification &) const noexcept = default;
  };
}
