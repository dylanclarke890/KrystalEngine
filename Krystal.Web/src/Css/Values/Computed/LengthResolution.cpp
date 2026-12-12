/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Conditional/ContainerQueryEvaluator.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/Units/LengthUnit.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitRatios.hpp"
#include "Krystal.Web/Css/Values/Units/UnitTraits.hpp"
#include "Krystal.Web/Css/Viewport/ZoomPrimitives.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>

namespace krys::web::css
{
  /// @brief A viewport @p dimension in CSS pixels: the view's are scaled by the page zoom, which the computed
  /// length gets again when it's used.
  static double AdjustValueForPageZoom(double dimension,
                                       const ToLengthConversionData &conversionData) noexcept
  {
    auto *renderView = conversionData.GetRenderView();
    return renderView ? dimension / renderView->ZoomFactor() : dimension;
  }

  static double LengthOfViewportPhysicalAxisForLogicalAxis(LogicalBoxAxis logicalAxis, const SizeF &size,
                                                           const ComputedStyle *style) noexcept
  {
    if (!style)
    {
      return 0;
    }

    switch (MapAxisLogicalToPhysical(style->GetWritingMode(), logicalAxis))
    {
      case BoxAxis::Horizontal: return size.Width();
      case BoxAxis::Vertical:   return size.Height();
    }

    krys_unreachable();
  }

  static double LengthOfViewportPhysicalAxisForLogicalAxis(LogicalBoxAxis logicalAxis, const SizeF &size,
                                                           const RenderView &renderView) noexcept
  {
    auto rootElement = renderView.GetDocument().DocumentElement();
    if (!rootElement)
    {
      return 0;
    }

    return LengthOfViewportPhysicalAxisForLogicalAxis(logicalAxis, size, rootElement->GetRenderStyle());
  }

  double ComputeUnzoomedNonCalcLengthDouble(double value, LengthUnit lengthUnit, PropertyId propertyToCompute,
                                            const FontCascade *fontCascadeForUnit,
                                            const RenderView *renderView) noexcept
  {
    using enum LengthUnit;

    switch (lengthUnit)
    {
      case Px: return value;
      case Cm: return pxPerCm * value;
      case Mm: return pxPerMm * value;
      case Q:  return pxPerQ * value;
      case In: return pxPerInch * value;
      case Pt: return pxPerPt * value;
      case Pc:
        return pxPerPc * value;

        // MARK: "font dependent" and "root font dependent" resolution

      case Em:
      case QuirkyEm:
      case Rem:
      {
        krys_debug_assert(fontCascadeForUnit);
        auto &fontDescription = fontCascadeForUnit->GetFontDescription();
        return ((propertyToCompute == PropertyId::FontSize) ? fontDescription.SpecifiedSize
                                                            : fontDescription.UnzoomedComputedSize())
               * value;
      }
      case Ex:
      case Rex:
      {
        krys_debug_assert(fontCascadeForUnit);
        auto &fontMetrics = fontCascadeForUnit->MetricsOfPrimaryFont();
        auto &fontDescription = fontCascadeForUnit->GetFontDescription();
        if (fontMetrics.XHeight)
        {
          return fontMetrics.XHeight.value() / fontDescription.UsedZoomFactor * value;
        }
        return ((propertyToCompute == PropertyId::FontSize) ? fontDescription.SpecifiedSize
                                                            : fontDescription.UnzoomedComputedSize())
               / 2.0 * value;
      }
      case Cap:
      case Rcap:
      {
        krys_debug_assert(fontCascadeForUnit);
        auto &fontMetrics = fontCascadeForUnit->MetricsOfPrimaryFont();
        auto zoom = fontCascadeForUnit->GetFontDescription().UsedZoomFactor;
        if (fontMetrics.CapHeight)
        {
          return fontMetrics.CapHeight.value() / zoom * value;
        }
        return fontMetrics.RoundedAscent() / zoom * value;
      }
      case Ch:
      case Rch:
      {
        krys_debug_assert(fontCascadeForUnit);
        return fontCascadeForUnit->ZeroWidth() / fontCascadeForUnit->GetFontDescription().UsedZoomFactor
               * value;
      }
      case Ic:
      case Ric:
      {
        krys_debug_assert(fontCascadeForUnit);
        return fontCascadeForUnit->MetricsOfPrimaryFont().IdeogramWidth.value_or(0)
               / fontCascadeForUnit->GetFontDescription().UsedZoomFactor * value;
      }

        // MARK: "viewport percentage" resolution

      case Vh: return renderView ? renderView->SizeForCSSDefaultViewportUnits().Height() / 100.0 * value : 0;
      case Vw: return renderView ? renderView->SizeForCSSDefaultViewportUnits().Width() / 100.0 * value : 0;
      case Vmax:
        return renderView ? renderView->SizeForCSSDefaultViewportUnits().MaxDimension() / 100.0 * value
                          : value;
      case Vmin:
        return renderView ? renderView->SizeForCSSDefaultViewportUnits().MinDimension() / 100.0 * value
                          : value;
      case Vb:
        return renderView
                 ? LengthOfViewportPhysicalAxisForLogicalAxis(
                     LogicalBoxAxis::Block, renderView->SizeForCSSDefaultViewportUnits(), *renderView)
                     / 100.0 * value
                 : 0;
      case Vi:
        return renderView
                 ? LengthOfViewportPhysicalAxisForLogicalAxis(
                     LogicalBoxAxis::Inline, renderView->SizeForCSSDefaultViewportUnits(), *renderView)
                     / 100.0 * value
                 : 0;
      case Svh: return renderView ? renderView->SizeForCSSSmallViewportUnits().Height() / 100.0 * value : 0;
      case Svw: return renderView ? renderView->SizeForCSSSmallViewportUnits().Width() / 100.0 * value : 0;
      case Svmax:
        return renderView ? renderView->SizeForCSSSmallViewportUnits().MaxDimension() / 100.0 * value : value;
      case Svmin:
        return renderView ? renderView->SizeForCSSSmallViewportUnits().MinDimension() / 100.0 * value : value;
      case Svb:
        return renderView ? LengthOfViewportPhysicalAxisForLogicalAxis(
                              LogicalBoxAxis::Block, renderView->SizeForCSSSmallViewportUnits(), *renderView)
                              / 100.0 * value
                          : 0;
      case Svi:
        return renderView ? LengthOfViewportPhysicalAxisForLogicalAxis(
                              LogicalBoxAxis::Inline, renderView->SizeForCSSSmallViewportUnits(), *renderView)
                              / 100.0 * value
                          : 0;
      case Lvh: return renderView ? renderView->SizeForCSSLargeViewportUnits().Height() / 100.0 * value : 0;
      case Lvw: return renderView ? renderView->SizeForCSSLargeViewportUnits().Width() / 100.0 * value : 0;
      case Lvmax:
        return renderView ? renderView->SizeForCSSLargeViewportUnits().MaxDimension() / 100.0 * value : value;
      case Lvmin:
        return renderView ? renderView->SizeForCSSLargeViewportUnits().MinDimension() / 100.0 * value : value;
      case Lvb:
        return renderView ? LengthOfViewportPhysicalAxisForLogicalAxis(
                              LogicalBoxAxis::Block, renderView->SizeForCSSLargeViewportUnits(), *renderView)
                              / 100.0 * value
                          : 0;
      case Lvi:
        return renderView ? LengthOfViewportPhysicalAxisForLogicalAxis(
                              LogicalBoxAxis::Inline, renderView->SizeForCSSLargeViewportUnits(), *renderView)
                              / 100.0 * value
                          : 0;
      case Dvh: return renderView ? renderView->SizeForCSSDynamicViewportUnits().Height() / 100.0 * value : 0;
      case Dvw: return renderView ? renderView->SizeForCSSDynamicViewportUnits().Width() / 100.0 * value : 0;
      case Dvmax:
        return renderView ? renderView->SizeForCSSDynamicViewportUnits().MaxDimension() / 100.0 * value
                          : value;
      case Dvmin:
        return renderView ? renderView->SizeForCSSDynamicViewportUnits().MinDimension() / 100.0 * value
                          : value;
      case Dvb:
        return renderView
                 ? LengthOfViewportPhysicalAxisForLogicalAxis(
                     LogicalBoxAxis::Block, renderView->SizeForCSSDynamicViewportUnits(), *renderView)
                     / 100.0 * value
                 : 0;
      case Dvi:
        return renderView
                 ? LengthOfViewportPhysicalAxisForLogicalAxis(
                     LogicalBoxAxis::Inline, renderView->SizeForCSSDynamicViewportUnits(), *renderView)
                     / 100.0 * value
                 : 0;

      case Lh:
      case Rlh:
      case Cqw:
      case Cqh:
      case Cqi:
      case Cqb:
      case Cqmin:
      case Cqmax:
      {
        krys_debug_assert_msg(false, "Line height and container-percentage units can't be resolved here.");
        return -1.0;
      }
    }

    krys_unreachable();
  }

  /// @brief The used line height @p lineHeight of @p style without the zoom its font is at.
  static double UnzoomedLineHeight(double lineHeight, const ComputedStyle &style) noexcept
  {
    return lineHeight / style.GetFontDescription().UsedZoomFactor;
  }

  double ComputeCanonicalNonCalcLengthDouble(double value, LengthUnit lengthUnit,
                                             const ToLengthConversionData &conversionData) noexcept
  {
    // The computed calculation scales its lengths by the conversion data's zoom, so it's left out here. Font
    // sizes aren't scaled by it.
    auto computedValue = ComputeNonCalcLengthDouble(value, lengthUnit, conversionData);
    if (conversionData.ComputingFontSize())
    {
      return computedValue;
    }
    return computedValue / conversionData.Zoom();
  }

  double ComputeNonCalcLengthDouble(double value, LengthUnit lengthUnit,
                                    const ToLengthConversionData &conversionData) noexcept
  {
    using enum LengthUnit;

    auto resolveContainerUnit = [&](cq::Axis physicalAxis) -> Maybe<double>
    {
      krys_debug_assert(physicalAxis == cq::Axis::Width || physicalAxis == cq::Axis::Height);

      conversionData.SetUsesContainerUnits();

      auto element = ShareRefPtr(conversionData.ElementForContainerUnitResolution());
      if (!element)
      {
        return null;
      }

      auto mode = !conversionData.Style()->GetPseudoElementType()
                    ? ContainerQueryEvaluator::SelectionMode::Element
                    : ContainerQueryEvaluator::SelectionMode::PseudoElement;

      // "The query container for each axis is the nearest ancestor container that accepts container size
      // queries on that axis."
      while ((element = ContainerQueryEvaluator::SelectContainer(physicalAxis, {}, *element, mode)))
      {
        auto *containerRenderer = DynamicDowncast<RenderBox>(element->Renderer());
        if (containerRenderer && containerRenderer->HasEligibleContainmentForSizeQuery())
        {
          // The container's size in its own CSS pixels.
          auto widthOrHeight = physicalAxis == cq::Axis::Width ? containerRenderer->ContentBoxWidth()
                                                               : containerRenderer->ContentBoxHeight();
          return widthOrHeight / containerRenderer->Style().UsedZoom() * value / 100;
        }
        // For pseudo-elements the element itself can be the container. Avoid looping forever.
        mode = ContainerQueryEvaluator::SelectionMode::Element;
      }
      return null;
    };

    switch (lengthUnit)
    {
      case Px: break;
      case Cm: value = pxPerCm * value; break;
      case Mm: value = pxPerMm * value; break;
      case Q:  value = pxPerQ * value; break;
      case In: value = pxPerInch * value; break;
      case Pt: value = pxPerPt * value; break;
      case Pc:
        value = pxPerPc * value;
        break;

        // MARK: "font dependent" resolution

      case Em:
      case QuirkyEm:
      case Ex:
      case Cap:
      case Ch:
      case Ic:
      {
        value = ComputeUnzoomedNonCalcLengthDouble(value, lengthUnit, conversionData.PropertyToCompute(),
                                                   &conversionData.FontCascadeForFontUnits());
        break;
      }

      case Lh:
      {
        if (conversionData.ComputingLineHeight() || conversionData.ComputingFontSize())
        {
          // Try to get the parent's computed line-height, or fall back to the initial line-height of this
          // element's font spacing.
          if (const auto *parentStyle = conversionData.ParentStyle())
          {
            value *= UnzoomedLineHeight(parentStyle->ComputedLineHeight(), *parentStyle);
          }
          else
          {
            const auto &fontCascade = conversionData.FontCascadeForFontUnits();
            value *= fontCascade.MetricsOfPrimaryFont().RoundedLineSpacing()
                     / fontCascade.GetFontDescription().UsedZoomFactor;
          }
        }
        else if (auto fixedLineHeight = conversionData.Style()->LineHeight().TryFixed())
        {
          value *= fixedLineHeight->UnresolvedValue();
        }
        else
        {
          value *=
            UnzoomedLineHeight(conversionData.ComputedLineHeightForFontUnits(), *conversionData.Style());
        }
        break;
      }

        // MARK: "root font dependent" resolution

      case Rcap:
      case Rch:
      case Rem:
      case Rex:
      case Ric:
      {
        const auto *rootStyle = conversionData.RootStyleForFontUnits();
        value = ComputeUnzoomedNonCalcLengthDouble(value, lengthUnit, conversionData.PropertyToCompute(),
                                                   rootStyle ? &rootStyle->GetFontCascade()
                                                             : &conversionData.FontCascadeForFontUnits());
        break;
      }

      case Rlh:
      {
        if (const auto *rootStyle = conversionData.RootStyleForLineHeightUnits())
        {
          if (conversionData.ComputingLineHeight() || conversionData.ComputingFontSize())
          {
            value *=
              UnzoomedLineHeight(rootStyle->ComputeLineHeight(rootStyle->SpecifiedLineHeight()), *rootStyle);
          }
          else
          {
            value *= UnzoomedLineHeight(rootStyle->ComputedLineHeight(), *rootStyle);
          }
        }
        break;
      }

        // MARK: "viewport-percentage" resolution

      case Vh:
        return value
               * AdjustValueForPageZoom(conversionData.DefaultViewportFactor().Height(), conversionData);

      case Vw:
        return value * AdjustValueForPageZoom(conversionData.DefaultViewportFactor().Width(), conversionData);

      case Vmax:
        return value
               * AdjustValueForPageZoom(conversionData.DefaultViewportFactor().MaxDimension(),
                                        conversionData);

      case Vmin:
        return value
               * AdjustValueForPageZoom(conversionData.DefaultViewportFactor().MinDimension(),
                                        conversionData);

      case Vb:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Block, conversionData.DefaultViewportFactor(), conversionData.Style()),
                 conversionData);

      case Vi:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Inline, conversionData.DefaultViewportFactor(), conversionData.Style()),
                 conversionData);

      case Svh:
        return value * AdjustValueForPageZoom(conversionData.SmallViewportFactor().Height(), conversionData);

      case Svw:
        return value * AdjustValueForPageZoom(conversionData.SmallViewportFactor().Width(), conversionData);

      case Svmax:
        return value
               * AdjustValueForPageZoom(conversionData.SmallViewportFactor().MaxDimension(), conversionData);

      case Svmin:
        return value
               * AdjustValueForPageZoom(conversionData.SmallViewportFactor().MinDimension(), conversionData);

      case Svb:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Block, conversionData.SmallViewportFactor(), conversionData.Style()),
                 conversionData);

      case Svi:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Inline, conversionData.SmallViewportFactor(), conversionData.Style()),
                 conversionData);

      case Lvh:
        return value * AdjustValueForPageZoom(conversionData.LargeViewportFactor().Height(), conversionData);

      case Lvw:
        return value * AdjustValueForPageZoom(conversionData.LargeViewportFactor().Width(), conversionData);

      case Lvmax:
        return value
               * AdjustValueForPageZoom(conversionData.LargeViewportFactor().MaxDimension(), conversionData);

      case Lvmin:
        return value
               * AdjustValueForPageZoom(conversionData.LargeViewportFactor().MinDimension(), conversionData);

      case Lvb:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Block, conversionData.LargeViewportFactor(), conversionData.Style()),
                 conversionData);

      case Lvi:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Inline, conversionData.LargeViewportFactor(), conversionData.Style()),
                 conversionData);

      case Dvh:
        return value
               * AdjustValueForPageZoom(conversionData.DynamicViewportFactor().Height(), conversionData);

      case Dvw:
        return value * AdjustValueForPageZoom(conversionData.DynamicViewportFactor().Width(), conversionData);

      case Dvmax:
        return value
               * AdjustValueForPageZoom(conversionData.DynamicViewportFactor().MaxDimension(),
                                        conversionData);

      case Dvmin:
        return value
               * AdjustValueForPageZoom(conversionData.DynamicViewportFactor().MinDimension(),
                                        conversionData);

      case Dvb:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Block, conversionData.DynamicViewportFactor(), conversionData.Style()),
                 conversionData);

      case Dvi:
        return value
               * AdjustValueForPageZoom(
                 LengthOfViewportPhysicalAxisForLogicalAxis(
                   LogicalBoxAxis::Inline, conversionData.DynamicViewportFactor(), conversionData.Style()),
                 conversionData);

        // MARK: "container-percentage" resolution

      case Cqw:
      {
        if (auto resolvedValue = resolveContainerUnit(cq::Axis::Width))
        {
          return *resolvedValue;
        }
        return ComputeNonCalcLengthDouble(value, Svw, conversionData);
      }

      case Cqh:
      {
        if (auto resolvedValue = resolveContainerUnit(cq::Axis::Height))
        {
          return *resolvedValue;
        }
        return ComputeNonCalcLengthDouble(value, Svh, conversionData);
      }

      case Cqi:
      {
        if (auto resolvedValue = resolveContainerUnit(
              conversionData.Style()->GetWritingMode().IsHorizontal() ? cq::Axis::Width : cq::Axis::Height))
        {
          return *resolvedValue;
        }
        return ComputeNonCalcLengthDouble(value, Svi, conversionData);
      }

      case Cqb:
      {
        if (auto resolvedValue = resolveContainerUnit(
              conversionData.Style()->GetWritingMode().IsHorizontal() ? cq::Axis::Height : cq::Axis::Width))
        {
          return *resolvedValue;
        }
        return ComputeNonCalcLengthDouble(value, Svb, conversionData);
      }

      case Cqmax:
      {
        if (value < 0)
        {
          return std::min(ComputeNonCalcLengthDouble(value, Cqb, conversionData),
                          ComputeNonCalcLengthDouble(value, Cqi, conversionData));
        }
        return std::max(ComputeNonCalcLengthDouble(value, Cqb, conversionData),
                        ComputeNonCalcLengthDouble(value, Cqi, conversionData));
      }

      case Cqmin:
      {
        if (value < 0)
        {
          return std::max(ComputeNonCalcLengthDouble(value, Cqb, conversionData),
                          ComputeNonCalcLengthDouble(value, Cqi, conversionData));
        }
        return std::min(ComputeNonCalcLengthDouble(value, Cqb, conversionData),
                        ComputeNonCalcLengthDouble(value, Cqi, conversionData));
      }
    }

    // We do not apply the zoom factor when we are computing the value of the font-size property. The zooming
    // for font sizes is much more complicated, since we have to worry about enforcing the minimum font size
    // preference as well as enforcing the implicit "smart minimum."
    if (conversionData.ComputingFontSize() || css::IsFontRelativeLength(css::ToUnitType(lengthUnit)))
    {
      return value;
    }

    return value * conversionData.Zoom();
  }

  bool EqualForLengthResolution(const ComputedStyle &styleA, const ComputedStyle &styleB) noexcept
  {
    // These properties affect results of `ComputeNonCalcLengthDouble` above.

    if (styleA.GetFontDescription().ComputedSize != styleB.GetFontDescription().ComputedSize)
    {
      return false;
    }
    if (styleA.GetFontDescription().SpecifiedSize != styleB.GetFontDescription().SpecifiedSize)
    {
      return false;
    }

    if (styleA.MetricsOfPrimaryFont().XHeight != styleB.MetricsOfPrimaryFont().XHeight)
    {
      return false;
    }
    if (styleA.MetricsOfPrimaryFont().ZeroWidth != styleB.MetricsOfPrimaryFont().ZeroWidth)
    {
      return false;
    }

    if (styleA.Zoom() != styleB.Zoom())
    {
      return false;
    }

    return true;
  }
}
