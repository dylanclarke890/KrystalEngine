#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDasharray.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDashoffset.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGRadiusComponent.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthResolution.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConversion.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Viewport/ZoomPrimitives.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::svg
{
  namespace
  {
    /// @brief The absolute length of the initial value of `font-size` (`medium`), which a length without an
    /// element resolves `em` against.
    constexpr float InitialFontSizeForDetachedSVGLengths = 16;

    /// @brief What 100% is in @p direction of @p viewport: its width, its height, or its normalised diagonal.
    /// @see https://svgwg.org/svg2-draft/coords.html#Units
    KRYS_NODISCARD float PercentageBasisInSVGViewport(LengthDirection direction, SizeF viewport) noexcept
    {
      switch (direction)
      {
        case LengthDirection::Horizontal:  return viewport.Width();
        case LengthDirection::Vertical:    return viewport.Height();
        case LengthDirection::Unspecified: return viewport.DiagonalLength() / std::sqrt(2.f);
      }
      krys_unreachable();
    }

    /// @brief The style an element's lengths resolve against: its own, or its nearest rendered ancestor's.
    KRYS_NODISCARD const css::ComputedStyle *StyleForSVGLengths(const SVGElement &element) noexcept
    {
      for (const Node *node = &element; node; node = node->ParentNode())
      {
        if (const auto *style = RenderedStyleOf(*node))
        {
          return style;
        }
      }
      return nullptr;
    }
  }

  LengthContext::LengthContext(const SVGElement *element, Maybe<SizeF> viewportSize) noexcept
      : _element(CreateWeakPtr(const_cast<SVGElement *>(element))), _viewportSize(viewportSize)
  {
  }

  LengthContext::~LengthContext() noexcept = default;

  RectF LengthContext::ResolveRectangle(const SVGElement *element, SVGUnitTypes::SVGUnitType units,
                                        const RectF &viewport, const Length &x, const Length &y,
                                        const Length &width, const Length &height) noexcept
  {
    krys_debug_assert(units != SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN);
    if (units == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)
    {
      LengthContext context(element, element ? null : Maybe<SizeF>(viewport.Size()));
      return {x.Value(context), y.Value(context), width.Value(context), height.Value(context)};
    }
    auto size = viewport.Size();
    auto resolve = [&](const Length &length)
    {
      return length.Fraction() * PercentageBasisInSVGViewport(length.Direction(), size);
    };
    return {resolve(x) + viewport.X(), resolve(y) + viewport.Y(), resolve(width), resolve(height)};
  }

  PointF LengthContext::ResolvePoint(const SVGElement *element, SVGUnitTypes::SVGUnitType units,
                                     const Length &x, const Length &y) noexcept
  {
    krys_debug_assert(units != SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN);
    if (units == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)
    {
      LengthContext context(element);
      return {x.Value(context), y.Value(context)};
    }
    return {x.Fraction(), y.Fraction()};
  }

  float LengthContext::ResolveLength(const SVGElement *element, SVGUnitTypes::SVGUnitType units,
                                     const Length &length) noexcept
  {
    krys_debug_assert(units != SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN);
    if (units == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)
    {
      return length.Value(LengthContext {element});
    }
    return length.Fraction();
  }

  template <typename T>
  float LengthContext::ValueForComputedLength(const T &length, css::ZoomFactor usedZoom,
                                              LengthDirection direction) const noexcept
  {
    return length.SwitchOn(
      [&](const typename T::Fixed &fixed) -> float { return css::ToUsed<float>(fixed, usedZoom); },
      [&](const typename T::Percentage &percentage) -> float
      { return percentage.Value / 100 * PercentageBasis(direction).value_or(0); },
      [&](const typename T::Calc &calc) -> float
      { return css::ToUsed<float>(calc, PercentageBasis(direction).value_or(0), usedZoom); },
      [](const auto &) -> float { return 0; });
  }

  float LengthContext::ValueForLength(const css::computed::PreferredSize &length, css::ZoomFactor usedZoom,
                                      LengthDirection direction) const noexcept
  {
    return ValueForComputedLength(length, usedZoom, direction);
  }

  float LengthContext::ValueForLength(const css::computed::LengthPercentage<> &length,
                                      css::ZoomFactor usedZoom, LengthDirection direction) const noexcept
  {
    return ValueForComputedLength(length, usedZoom, direction);
  }

  float LengthContext::ValueForLength(const css::computed::LengthPercentage<css::NonNegative> &length,
                                      css::ZoomFactor usedZoom, LengthDirection direction) const noexcept
  {
    return ValueForComputedLength(length, usedZoom, direction);
  }

  float LengthContext::ValueForLength(const css::computed::SVGRadiusComponent &length,
                                      css::ZoomFactor usedZoom, LengthDirection direction) const noexcept
  {
    return ValueForComputedLength(length, usedZoom, direction);
  }

  float LengthContext::ValueForLength(const css::computed::StrokeDasharrayValue &length,
                                      css::ZoomFactor usedZoom, LengthDirection direction) const noexcept
  {
    return ValueForComputedLength(length, usedZoom, direction);
  }

  float LengthContext::ValueForLength(const css::computed::StrokeDashoffset &length, css::ZoomFactor usedZoom,
                                      LengthDirection direction) const noexcept
  {
    return ValueForComputedLength(length, usedZoom, direction);
  }

  float LengthContext::ValueForLength(const css::computed::StrokeWidth &length, css::ZoomFactor usedZoom,
                                      LengthDirection direction) const noexcept
  {
    return ValueForComputedLength(length, usedZoom, direction);
  }

  float LengthContext::WithinLimits(float length, const css::ComputedStyle &style,
                                    LengthDirection direction) const noexcept
  {
    auto zoom = style.UsedZoomForLength();
    auto isWidth = direction == LengthDirection::Horizontal;
    const auto &maximum = isWidth ? style.MaxWidth() : style.MaxHeight();
    const auto &minimum = isWidth ? style.MinWidth() : style.MinHeight();
    if (maximum.IsSpecified())
    {
      length = std::min(length, ValueForComputedLength(maximum, zoom, direction));
    }
    if (minimum.IsSpecified())
    {
      length = std::max(length, ValueForComputedLength(minimum, zoom, direction));
    }
    return length;
  }

  Maybe<float> LengthContext::UserUnitsPer(css::LengthPercentageUnit unit,
                                           LengthDirection direction) const noexcept
  {
    if (unit == css::LengthPercentageUnit::Percentage)
    {
      auto basis = PercentageBasis(direction);
      return basis ? Maybe<float> {*basis / 100} : null;
    }
    auto lengthUnit = css::ToUnit<css::LengthUnit>(css::ToUnitType(unit));
    if (!lengthUnit)
    {
      return null;
    }
    if (!css::ConversionToCanonicalUnitRequiresConversionData(*lengthUnit))
    {
      return ClampTo<float>(css::ComputeNonCalcLengthDouble(1, *lengthUnit, {}));
    }
    // Font-relative lengths resolve without the zoom, which the SVG subtree gets as a whole as a transform.
    if (auto conversionData = ConversionData())
    {
      return ClampTo<float>(css::ComputeNonCalcLengthDouble(1, *lengthUnit, *conversionData));
    }
    // Without an element, font sizes are the initial value's; nothing else font- or viewport-relative
    // resolves.
    if (!_element && (*lengthUnit == css::LengthUnit::Em || *lengthUnit == css::LengthUnit::Rem))
    {
      return InitialFontSizeForDetachedSVGLengths;
    }
    return null;
  }

  Maybe<float> LengthContext::PercentageBasis(LengthDirection direction) const noexcept
  {
    if (auto viewport = ViewportSize())
    {
      return PercentageBasisInSVGViewport(direction, *viewport);
    }
    // A length without an element or a viewport takes 100 as the size of its viewport.
    if (!_element)
    {
      return 100.f;
    }
    return null;
  }

  Maybe<css::ToLengthConversionData> LengthContext::ConversionData() const noexcept
  {
    auto element = ShareRefPtr(_element.get());
    if (!element)
    {
      return null;
    }
    auto *style = StyleForSVGLengths(*element);
    if (!style)
    {
      return null;
    }
    const css::ComputedStyle *rootStyle = nullptr;
    if (auto root = element->NodeDocument().DocumentElement())
    {
      rootStyle = RenderedStyleOf(*root);
    }
    const css::ComputedStyle *parentStyle = nullptr;
    if (const auto *parent = RenderedStyleOf(*element) ? element->ParentElementInComposedTree() : nullptr)
    {
      parentStyle = RenderedStyleOf(*parent);
    }
    return css::ToLengthConversionData {*style, rootStyle, parentStyle,
                                        element->NodeDocument().GetRenderView(), element.get()};
  }

  Maybe<SizeF> LengthContext::ViewportSize() const noexcept
  {
    if (_element && !_viewportSize)
    {
      _viewportSize = ComputeViewportSize();
    }
    return _viewportSize;
  }

  Maybe<SizeF> LengthContext::ComputeViewportSize() const noexcept
  {
    krys_debug_assert(_element);

    // The outermost `svg` resolves against its viewport without the zoom: the SVG subtree gets the zoom as
    // a whole as a transform, so lengths inside it exclude it too.
    if (_element->IsOutermostSVGSVGElement())
    {
      return Downcast<SVGSvgElement>(*_element).CurrentViewportSizeExcludingZoom();
    }

    // Otherwise the SVG viewport is the nearest `svg` ancestor's: its viewBox if it has one.
    RefPtr svg = ShareRefPtr(_element->OwnerSVGElement());
    if (!svg)
    {
      return null;
    }
    auto size = svg->CurrentViewBoxRect().Size();
    return size.IsEmpty() ? svg->CurrentViewportSizeExcludingZoom() : size;
  }
}
