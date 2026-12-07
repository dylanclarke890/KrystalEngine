/*
 * Copyright (C) 2004, 2005, 2006 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2007-2025 Apple Inc. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2014 Adobe Systems Incorporated. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/Svg/SVGLengthContext.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/SVGStrokeDasharray.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/SVGStrokeDashoffset.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGCenterCoordinateComponent.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGCoordinateComponent.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGRadius.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGRadiusComponent.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Modules/Viewport/ZoomPrimitives.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"
#include "Krystal.Web/Svg/Elements/SVGSvgElement.hpp"
#include <cmath>
#include <numbers>

namespace krys::web
{
  SVGLengthContext::SVGLengthContext(const SVGElement *context, const Maybe<SizeF> &viewportSize) noexcept
      : _context(CreateWeakPtr(const_cast<SVGElement *>(context))),
        _viewportSize(!_context ? viewportSize : Maybe<SizeF> {})
  {
  }

  SVGLengthContext::~SVGLengthContext() noexcept = default;

  RectF SVGLengthContext::ResolveRectangle(const SVGElement *context, SVGUnitTypes::SVGUnitType type,
                                           const RectF &viewport, const SVGLengthValue &x,
                                           const SVGLengthValue &y, const SVGLengthValue &width,
                                           const SVGLengthValue &height) noexcept
  {
    krys_debug_assert(type != SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN);
    if (type != SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)
    {
      auto viewportSize = viewport.Size();
      return RectF(
        ConvertValueFromPercentageToUserUnits(x.ValueAsPercentage(), x.LengthMode(), viewportSize)
          + viewport.X(),
        ConvertValueFromPercentageToUserUnits(y.ValueAsPercentage(), y.LengthMode(), viewportSize)
          + viewport.Y(),
        ConvertValueFromPercentageToUserUnits(width.ValueAsPercentage(), width.LengthMode(), viewportSize),
        ConvertValueFromPercentageToUserUnits(height.ValueAsPercentage(), height.LengthMode(), viewportSize));
    }

    SVGLengthContext lengthContext(context, viewport.Size());
    return RectF(x.Value(lengthContext), y.Value(lengthContext), width.Value(lengthContext),
                 height.Value(lengthContext));
  }

  PointF SVGLengthContext::ResolvePoint(const SVGElement *context, SVGUnitTypes::SVGUnitType type,
                                        const SVGLengthValue &x, const SVGLengthValue &y) noexcept
  {
    krys_debug_assert(type != SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN);
    if (type == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)
    {
      SVGLengthContext lengthContext(context);
      return PointF(x.Value(lengthContext), y.Value(lengthContext));
    }

    // FIXME: valueAsPercentage() won't be correct for eg. cm units. They need to be resolved in user space
    // and then be considered in objectBoundingBox space.
    return PointF(x.ValueAsPercentage(), y.ValueAsPercentage());
  }

  float SVGLengthContext::ResolveLength(const SVGElement *context, SVGUnitTypes::SVGUnitType type,
                                        const SVGLengthValue &x) noexcept
  {
    krys_debug_assert(type != SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN);
    if (type == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)
    {
      SVGLengthContext lengthContext(context);
      return x.Value(lengthContext);
    }

    // FIXME: valueAsPercentage() won't be correct for eg. cm units. They need to be resolved in user space
    // and then be considered in objectBoundingBox space.
    return x.ValueAsPercentage();
  }

  namespace
  {
    KRYS_NODISCARD float DimensionForLengthMode(SVGLengthMode mode, SizeF viewportSize) noexcept
    {
      switch (mode)
      {
        case SVGLengthMode::Width:
        {
          return viewportSize.Width();
        }
        case SVGLengthMode::Height:
        {
          return viewportSize.Height();
        }
        case SVGLengthMode::Other:
        {
          return viewportSize.DiagonalLength() / std::numbers::sqrt2_v<float>;
        }
      }
      krys_assert_msg(false, "Not reached");
      return 0;
    }
  }

  template <typename TSize>
  float SVGLengthContext::ValueForSizeType(const TSize &size, style::ZoomFactor usedZoom,
                                           SVGLengthMode lengthMode) noexcept
  requires(TSize::Fixed::Range.ZoomOptions == css::RangeZoomOptions::Unzoomed
           || TSize::Calc::Range.ZoomOptions == css::RangeZoomOptions::Unzoomed)
  {
    return size.SwitchOn(
      [&](const typename TSize::Fixed &fixed) -> float { return style::Evaluate<float>(fixed, usedZoom); },
      [&](const typename TSize::Percentage &percentage) -> float
      {
        auto result = ConvertValueFromPercentageToUserUnits(percentage.Value / 100, lengthMode);
        if (result.HasException())
        {
          return 0;
        }
        return result.ReleaseValue();
      },
      [&](const typename TSize::Calc &calc) -> float
      {
        auto viewportSize = this->ViewportSize().value_or(SizeF {});
        return style::Evaluate<float>(calc, DimensionForLengthMode(lengthMode, viewportSize), usedZoom);
      },
      [&](const auto &) -> float { return 0; });
  }

  template <typename TSize>
  float SVGLengthContext::ValueForSizeType(const TSize &size, style::ZoomNeeded zoomNeeded,
                                           SVGLengthMode lengthMode) noexcept
  {
    return size.SwitchOn(
      [&](const typename TSize::Fixed &fixed) -> float { return style::Evaluate<float>(fixed, zoomNeeded); },
      [&](const typename TSize::Percentage &percentage) -> float
      {
        auto result = ConvertValueFromPercentageToUserUnits(percentage.Value / 100, lengthMode);
        if (result.HasException())
        {
          return 0;
        }
        return result.ReleaseValue();
      },
      [&](const typename TSize::Calc &calc) -> float
      {
        auto viewportSize = this->ViewportSize().value_or(SizeF {});
        return style::Evaluate<float>(calc, DimensionForLengthMode(lengthMode, viewportSize), zoomNeeded);
      },
      [&](const auto &) -> float { return 0; });
  }

  float SVGLengthContext::ValueForLength(const css::computed::PreferredSize &size, style::ZoomFactor usedZoom,
                                         SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, usedZoom, lengthMode);
  }

  float SVGLengthContext::ValueForLength(const css::computed::SVGCenterCoordinateComponent &size,
                                         style::ZoomNeeded zoomNeeded, SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, zoomNeeded, lengthMode);
  }

  float SVGLengthContext::ValueForLength(const css::computed::SVGCoordinateComponent &size,
                                         style::ZoomNeeded zoomNeeded, SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, zoomNeeded, lengthMode);
  }

  float SVGLengthContext::ValueForLength(const css::computed::SVGRadius &size, style::ZoomNeeded zoomNeeded,
                                         SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, zoomNeeded, lengthMode);
  }

  float SVGLengthContext::ValueForLength(const css::computed::SVGRadiusComponent &size,
                                         style::ZoomNeeded zoomNeeded, SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, zoomNeeded, lengthMode);
  }

  float SVGLengthContext::ValueForLength(const css::computed::SVGStrokeDasharrayValue &size,
                                         style::ZoomNeeded zoomNeeded, SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, zoomNeeded, lengthMode);
  }

  float SVGLengthContext::ValueForLength(const css::computed::SVGStrokeDashoffset &size,
                                         style::ZoomNeeded zoomNeeded, SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, zoomNeeded, lengthMode);
  }

  float SVGLengthContext::ValueForLength(const css::computed::StrokeWidth &size, style::ZoomNeeded zoomNeeded,
                                         SVGLengthMode lengthMode) noexcept
  {
    return ValueForSizeType(size, zoomNeeded, lengthMode);
  }

  float SVGLengthContext::ComputeNonCalcLength(float inputValue, css::LengthUnit unit) const noexcept
  {
    if (!css::ConversionToCanonicalUnitRequiresConversionData(unit))
    {
      return ClampTo<float>(style::ComputeNonCalcLengthDouble(inputValue, unit, {}));
    }

    auto conversionData = CssConversionData();
    if (!conversionData)
    {
      return 0.0f;
    }

    auto resolvedValue = ClampTo<float>(style::ComputeNonCalcLengthDouble(inputValue, unit, *conversionData));

    // "Font dependent" or "Root font dependent" resolve against computed font sizes, which may include
    // CSS zoom scaling. However, lengths within the SVG subtree shall be resolved
    // excluding zoom, because the (anonymous) RenderSVGViewportContainer applies zooming
    // for the whole SVG subtree as an affine transform. Therefore any font-relative length
    // within the SVG subtree needs to exclude the 'zoom' information.
    if (css::IsFontRelativeLength(css::ToUnitType(unit)))
    {
      resolvedValue = RemoveZoomFromFontOrRootFontRelativeLength(resolvedValue, unit);
    }

    return resolvedValue;
  }

  float SVGLengthContext::RemoveZoomFromFontOrRootFontRelativeLength(float value,
                                                                     css::LengthUnit unit) const noexcept
  {
    RefPtr<const SVGSvgElement> svgElement = ShareRefPtr(
      _context->IsOutermostSVGSVGElement() ? Downcast<SVGSvgElement>(_context.get())
                                           : DynamicDowncast<SVGSvgElement>(_context->ViewportElement()));

    if (!svgElement || !svgElement->Renderer())
    {
      return value;
    }

    float usedZoom = 1.0f;

    if (css::IsRootFontRelativeLength(css::ToUnitType(unit)))
    {
      if (auto *rootRenderer = svgElement->NodeDocument().DocumentElement()->Renderer())
      {
        usedZoom = rootRenderer->Style().UsedZoom();
      }
    }
    else if (css::IsFontRelativeLength(css::ToUnitType(unit)))
    {
      usedZoom = svgElement->Renderer()->Style().UsedZoom();
    }

    return (usedZoom != 1.0f) ? value / usedZoom : value;
  }

  ExceptionOr<float> SVGLengthContext::ResolveValueToUserUnits(float value,
                                                               const css::LengthPercentageUnit &targetUnit,
                                                               SVGLengthMode lengthMode) const noexcept
  {
    switch (targetUnit)
    {
      case css::LengthPercentageUnit::Percentage:
      {
        return ConvertValueFromPercentageToUserUnits(static_cast<float>(value / 100.0), lengthMode);
      }

      case css::LengthPercentageUnit::Ex:
      {
        // FIXME: Legacy quirk. Using the computeNonCalcLengthDouble conversion here causes test failures
        // (e.g. coords-units-03-b.svg drifting from 150 > ~139). Needs deeper investigation before unifying.
        return ConvertValueFromEXSToUserUnits(value);
      }

      default:
      {
        auto cssUnit = css::ToUnitType(targetUnit);
        auto lengthUnit = css::ToUnit<css::LengthUnit>(cssUnit);

        if (!lengthUnit)
        {
          return Exception {ExceptionCode::NotSupportedError};
        }

        return ComputeNonCalcLength(value, *lengthUnit);
      }
    }
  }

  ExceptionOr<css::specified::LengthPercentage<>>
    SVGLengthContext::ResolveValueFromUserUnits(float value, const css::LengthPercentageUnit &targetUnit,
                                                SVGLengthMode lengthMode) const noexcept
  {
    switch (targetUnit)
    {
      case css::LengthPercentageUnit::Percentage:
      {
        auto percent = ConvertValueFromUserUnitsToPercentage(value, lengthMode);
        if (percent.HasException())
        {
          return percent.ReleaseException();
        }
        return css::specified::LengthPercentage<>(targetUnit, percent.ReleaseValue());
      }

      case css::LengthPercentageUnit::Ex:
      {
        auto exVal = ConvertValueFromUserUnitsToEXS(value);
        if (exVal.HasException())
        {
          return exVal.ReleaseException();
        }
        return css::specified::LengthPercentage<>(targetUnit, exVal.ReleaseValue());
      }

      default:
      {
        auto cssUnit = css::ToUnitType(targetUnit);
        auto lengthUnit = css::ToUnit<css::LengthUnit>(cssUnit);

        if (!lengthUnit)
        {
          return Exception {ExceptionCode::NotSupportedError};
        }

        auto pxPerUnit = ComputeNonCalcLength(1.0, *lengthUnit);
        if (!pxPerUnit)
        {
          return Exception {ExceptionCode::NotSupportedError};
        }

        return css::specified::LengthPercentage<>(targetUnit, value / pxPerUnit);
      }
    }
  }

  ExceptionOr<float>
    SVGLengthContext::ConvertValueFromUserUnitsToPercentage(float value,
                                                            SVGLengthMode lengthMode) const noexcept
  {
    auto viewportSize = this->ViewportSize();
    if (!viewportSize)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    if (auto divisor = DimensionForLengthMode(lengthMode, *viewportSize))
    {
      return value / divisor * 100;
    }

    return value;
  }

  ExceptionOr<float>
    SVGLengthContext::ConvertValueFromPercentageToUserUnits(float value,
                                                            SVGLengthMode lengthMode) const noexcept
  {
    auto viewportSize = this->ViewportSize();
    if (!viewportSize)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    return ConvertValueFromPercentageToUserUnits(value, lengthMode, *viewportSize);
  }

  float SVGLengthContext::ConvertValueFromPercentageToUserUnits(float value, SVGLengthMode lengthMode,
                                                                SizeF viewportSize) noexcept
  {
    return value * DimensionForLengthMode(lengthMode, viewportSize);
  }

  namespace
  {
    KRYS_NODISCARD const RenderStyle *RenderStyleForLengthResolving(const SVGElement *context) noexcept
    {
      if (!context)
      {
        return nullptr;
      }

      const Node *currentContext = context;
      do
      {
        if (currentContext->Renderer())
        {
          return &currentContext->Renderer()->Style();
        }
        currentContext = currentContext->ParentNode();
      } while (currentContext);

      return nullptr;
    }

    KRYS_NODISCARD const RenderStyle *RootRenderStyleForLengthResolving(const SVGElement *svgElement) noexcept
    {
      if (!svgElement)
      {
        return nullptr;
      }

      RefPtr<const Element> rootElement = svgElement->NodeDocument().DocumentElement();
      if (!rootElement || !rootElement->Renderer())
      {
        return nullptr;
      }

      return &rootElement->Renderer()->Style();
    }
  }

  Maybe<css::ToLengthConversionData> SVGLengthContext::CssConversionData() const noexcept
  {
    auto element = ShareRefPtr(Context());
    if (!element)
    {
      return {};
    }

    auto *currentStyle = RenderStyleForLengthResolving(element.get());
    if (!currentStyle)
    {
      return {};
    }

    auto *rootStyle = RootRenderStyleForLengthResolving(element.get());

    const RenderStyle *parentStyle = nullptr;
    if (auto *renderer = element->Renderer())
    {
      parentStyle = renderer->ParentStyle();
    }

    return css::ToLengthConversionData {
      *currentStyle, rootStyle, parentStyle, element->NodeDocument().GetRenderView(), element.get(),
    };
  }

  const SVGElement *SVGLengthContext::Context() const noexcept
  {
    return _context.get();
  }

  ExceptionOr<float> SVGLengthContext::ConvertValueFromUserUnitsToEXS(float value) const noexcept
  {
    auto *style = RenderStyleForLengthResolving(Context());
    if (!style)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // Use of ceil allows a pixel match to the W3Cs expected output of coords-units-03-b.svg
    // if this causes problems in real world cases maybe it would be best to remove this
    float xHeight = std::ceil(style->MetricsOfPrimaryFont().XHeight.value_or(0));
    if (!xHeight)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    return value / xHeight;
  }

  ExceptionOr<float> SVGLengthContext::ConvertValueFromEXSToUserUnits(float value) const noexcept
  {
    auto *style = RenderStyleForLengthResolving(Context());
    if (!style)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // Use of ceil allows a pixel match to the W3Cs expected output of coords-units-03-b.svg
    // if this causes problems in real world cases maybe it would be best to remove this
    return value * std::ceil(style->MetricsOfPrimaryFont().XHeight.value_or(0));
  }

  Maybe<SizeF> SVGLengthContext::ViewportSize() const noexcept
  {
    if (!_context)
    {
      return _viewportSize;
    }

    if (!_viewportSize)
    {
      _viewportSize = ComputeViewportSize();
    }

    return _viewportSize;
  }

  Maybe<SizeF> SVGLengthContext::ComputeViewportSize() const noexcept
  {
    krys_debug_assert(_context);

    // Root <svg> element lengths are resolved against the top level viewport,
    // however excluding 'zoom' induced scaling. Length within the <svg> subtree
    // shall be resolved against the 'vanilla' viewport size, excluding zoom, because
    // the (anonymous) RenderSVGViewportContainer (first and only child of RenderSVGRoot)
    // applies zooming/panning for the whole SVG subtree as affine transform. Therefore
    // any length within the SVG subtree needs to exclude the 'zoom' information.
    if (_context->IsOutermostSVGSVGElement())
    {
      return Downcast<SVGSvgElement>(*Context()).CurrentViewportSizeExcludingZoom();
    }

    // Take size from nearest SVGSVGElement, skipping over <symbol> elements.
    RefPtr<const SVGSvgElement> svg = ShareRefPtr(
      DynamicDowncast<SVGSvgElement>(_context->ViewportElement(SVGElement::ViewportElementType::SVGSVGOnly)));
    if (!svg)
    {
      return {};
    }

    auto viewportSize = svg->CurrentViewBoxRect().Size();
    if (viewportSize.IsEmpty())
    {
      viewportSize = svg->CurrentViewportSizeExcludingZoom();
    }

    return viewportSize;
  }
}
