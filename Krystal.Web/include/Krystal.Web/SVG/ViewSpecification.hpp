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

    /// @brief Parses the spatial part of a media fragment, `xywh=` then maybe `pixel:` or `percent:` and four
    /// numbers, as the view of an `<svg>` whose size is @p size: that rectangle, in user units or percent of
    /// the size.
    KRYS_NODISCARD static Maybe<ViewSpecification> ParseSpaceSegment(DOMStringView fragment,
                                                                     SizeF size) noexcept;

    KRYS_NODISCARD bool operator==(const ViewSpecification &) const noexcept = default;
  };
}
