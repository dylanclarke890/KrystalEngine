#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberForward.hpp"
#include "Krystal.Web/CSS/Values/Units/LengthPercentageUnit.hpp"
#include "Krystal.Web/SVG/Length.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web
{
  class SVGElement;
}

namespace krys::web::css
{
  class ComputedStyle;
  class ToLengthConversionData;
  struct ZoomFactor;
}

namespace krys::web::svg
{
  /// @brief What lengths resolve against: an element's style and SVG viewport, or a given viewport.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGLength
  class LengthContext
  {
  private:
    WeakPtr<SVGElement> _element;
    mutable Maybe<SizeF> _viewportSize;

  public:
    /// @param element The element whose style and SVG viewport lengths resolve against.
    /// @param viewportSize The SVG viewport size, in place of the one the element is in; without either,
    /// percentages are of 100.
    explicit LengthContext(const SVGElement *element, Maybe<SizeF> viewportSize = null) noexcept;

    ~LengthContext() noexcept;

    /// @brief The rectangle @p x, @p y, @p width and @p height give, in @p viewport for user space or as
    /// fractions of it for the object bounding box.
    KRYS_NODISCARD static RectF ResolveRectangle(const SVGElement *element, SVGUnitTypes::SVGUnitType units,
                                                 const RectF &viewport, const Length &x, const Length &y,
                                                 const Length &width, const Length &height) noexcept;

    /// @brief The rectangle @p element's `x`, `y`, `width` and `height` give, resolved for @p context.
    template <typename T>
    KRYS_NODISCARD static RectF ResolveRectangle(const SVGElement *context, const T &element,
                                                 SVGUnitTypes::SVGUnitType units,
                                                 const RectF &viewport) noexcept
    {
      return ResolveRectangle(context, units, viewport, element.X(), element.Y(), element.Width(),
                              element.Height());
    }

    template <typename T>
    KRYS_NODISCARD static RectF ResolveRectangle(const T &element, SVGUnitTypes::SVGUnitType units,
                                                 const RectF &viewport) noexcept
    {
      return ResolveRectangle(&element, element, units, viewport);
    }

    KRYS_NODISCARD static PointF ResolvePoint(const SVGElement *element, SVGUnitTypes::SVGUnitType units,
                                              const Length &x, const Length &y) noexcept;

    KRYS_NODISCARD static float ResolveLength(const SVGElement *element, SVGUnitTypes::SVGUnitType units,
                                              const Length &length) noexcept;

    KRYS_NODISCARD float ValueForLength(const css::computed::PreferredSize &, css::ZoomFactor usedZoom,
                                        LengthDirection = LengthDirection::Unspecified) const noexcept;

    KRYS_NODISCARD float ValueForLength(const css::computed::LengthPercentage<> &, css::ZoomFactor usedZoom,
                                        LengthDirection = LengthDirection::Unspecified) const noexcept;

    KRYS_NODISCARD float ValueForLength(const css::computed::LengthPercentage<css::NonNegative> &,
                                        css::ZoomFactor usedZoom,
                                        LengthDirection = LengthDirection::Unspecified) const noexcept;

    KRYS_NODISCARD float ValueForLength(const css::computed::SVGRadiusComponent &, css::ZoomFactor usedZoom,
                                        LengthDirection = LengthDirection::Unspecified) const noexcept;

    KRYS_NODISCARD float ValueForLength(const css::computed::StrokeDasharrayValue &, css::ZoomFactor usedZoom,
                                        LengthDirection = LengthDirection::Unspecified) const noexcept;

    KRYS_NODISCARD float ValueForLength(const css::computed::StrokeDashoffset &, css::ZoomFactor usedZoom,
                                        LengthDirection = LengthDirection::Unspecified) const noexcept;

    KRYS_NODISCARD float ValueForLength(const css::computed::StrokeWidth &, css::ZoomFactor usedZoom,
                                        LengthDirection = LengthDirection::Unspecified) const noexcept;

    /// @brief @p length, a width or height, within the `min-width` and `max-width`, or `min-height` and
    /// `max-height`, of @p style. Sizing keywords don't limit it.
    /// @param direction Which of those it is.
    /// @see https://svgwg.org/svg2-draft/geometry.html#Sizing
    KRYS_NODISCARD float WithinLimits(float length, const css::ComputedStyle &style,
                                      LengthDirection direction) const noexcept;

    /// @brief How many user units one @p unit is; null if that can't be resolved here.
    KRYS_NODISCARD Maybe<float> UserUnitsPer(css::LengthPercentageUnit unit,
                                             LengthDirection direction) const noexcept;

    /// @brief The size of the SVG viewport percentages are of; null if there isn't one.
    KRYS_NODISCARD Maybe<SizeF> ViewportSize() const noexcept;

    /// @brief What 100% is in @p direction; null if there's no SVG viewport.
    KRYS_NODISCARD Maybe<float> PercentageBasis(LengthDirection direction) const noexcept;

    /// @brief What converts the element's font-relative and viewport-relative lengths; null without one.
    KRYS_NODISCARD Maybe<css::ToLengthConversionData> ConversionData() const noexcept;

  private:
    KRYS_NODISCARD Maybe<SizeF> ComputeViewportSize() const noexcept;

    template <typename T>
    KRYS_NODISCARD float ValueForComputedLength(const T &length, css::ZoomFactor usedZoom,
                                                LengthDirection direction) const noexcept;
  };
}
