/**
 * Copyright (C) 2006-2025 Apple Inc. All rights reserved.
 *           (C) 2008 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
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
 *
 */

#include "Krystal.Web/Rendering/FormControls/RenderTextControl.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextFormControlElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderTextControlSingleLine.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include <cmath>

namespace krys::web
{
  RenderTextControl::RenderTextControl(Type type, HTMLTextFormControlElement &element,
                                       css::ComputedStyle &&style) noexcept
      : RenderBlockFlow(type, element, krys::move(style), {BlockFlowFlag::IsTextControl})
  {
    krys_debug_assert(IsRenderTextControl());
  }

  RenderTextControl::~RenderTextControl() noexcept = default;

  HTMLTextFormControlElement &RenderTextControl::TextFormControlElement() const noexcept
  {
    return Downcast<HTMLTextFormControlElement>(*GetElement());
  }

  RefPtr<html::TextControlInnerTextElement> RenderTextControl::InnerTextElement() const noexcept
  {
    return TextFormControlElement().InnerTextElement();
  }

  void RenderTextControl::StyleDidChange(css::StyleDifference diff,
                                         const css::ComputedStyle *oldStyle) noexcept
  {
    RenderBlockFlow::StyleDidChange(diff, oldStyle);
    auto innerText = InnerTextElement();
    if (!innerText)
    {
      return;
    }
    auto *innerTextRenderer = innerText->Renderer();
    if (innerTextRenderer && oldStyle)
    {
      // FIXME: The height property of the inner text block style may be mutated by
      // RenderTextControlSingleLine::layout. See if the original has changed before setting it and triggering
      // a layout.
      auto newInnerTextStyle = TextFormControlElement().CreateInnerTextStyle(Style());
      auto oldInnerTextStyle = TextFormControlElement().CreateInnerTextStyle(*oldStyle);
      if (newInnerTextStyle != oldInnerTextStyle)
      {
        innerText->SetBoxStyle(css::ComputedStyle::CloneIncludingPseudoElements(newInnerTextStyle));
        innerTextRenderer->SetStyle(krys::move(newInnerTextStyle));
      }
      else if (diff == css::StyleDifferenceResult::RepaintIfText
               || diff == css::StyleDifferenceResult::Repaint)
      {
        // Repaint is expected to be propagated down to the shadow tree when non-inherited style property
        // changes (e.g. text-decoration-color) since that's where the value actually takes effect.
        innerTextRenderer->Repaint();
      }
    }
    TextFormControlElement().UpdatePlaceholderVisibility();
  }

  int32 RenderTextControl::ScrollbarThickness() const noexcept
  {
    // FIXME: We should get the size of the scrollbar from the RenderTheme instead.
    return ScrollbarTheme::Theme().ScrollbarThickness(
      css::ToPlatform<css::computed::ScrollbarWidth> {}(Style().ScrollbarWidth()),
      OverlayScrollbarSizeRelevancy::IgnoreOverlayScrollbarSize);
  }

  RenderBox::LogicalExtentComputedValues
    RenderTextControl::ComputeLogicalHeight(LayoutUnit logicalHeight, LayoutUnit logicalTop) const noexcept
  {
    auto innerText = InnerTextElement();
    if (!innerText)
    {
      return RenderBox::ComputeLogicalHeight(LayoutUnit(), LayoutUnit());
    }

    if (Style().FieldSizing() == css::computed::FieldSizing::Content)
    {
      auto logicalHeightExtent = RenderBox::ComputeLogicalHeight(logicalHeight, logicalTop);
      if (Style().LogicalHeight().IsSpecified())
      {
        return logicalHeightExtent;
      }

      auto placeholderLogicalHeight = [&]() -> LayoutUnit
      {
        auto *placeholder = TextFormControlElement().PlaceholderElement();
        if (!placeholder)
        {
          return {};
        }
        auto *placeholderBox = placeholder->GetRenderBox();
        if (!placeholderBox)
        {
          return {};
        }
        return placeholderBox
          ->ComputeLogicalHeight(placeholderBox->LogicalHeight(), placeholderBox->LogicalTop())
          .Extent;
      };
      logicalHeightExtent.Extent = std::max(logicalHeightExtent.Extent, placeholderLogicalHeight());
      return logicalHeightExtent;
    }

    if (auto *innerTextBox = innerText->GetRenderBox())
    {
      LayoutUnit nonContentHeight =
        innerTextBox->BorderAndPaddingLogicalHeight() + innerTextBox->MarginLogicalHeight();
      logicalHeight = ComputeControlLogicalHeight(innerTextBox->LineHeight(), nonContentHeight);

      // We are able to have a horizontal scrollbar if the overflow style is scroll, or if its auto and
      // there's no word wrap.
      auto shouldIncludeScrollbarHeight = [&]
      {
        auto &style = Style();
        auto isHorizontalWritingMode = IsHorizontalWritingMode();
        return (isHorizontalWritingMode && style.OverflowX() == css::computed::Overflow::Scroll)
               || (!isHorizontalWritingMode && style.OverflowY() == css::computed::Overflow::Scroll);
      };
      if (shouldIncludeScrollbarHeight())
      {
        logicalHeight += ScrollbarThickness();
      }

      // FIXME: The logical height of the inner text box should have been added
      // before calling computeLogicalHeight to avoid this hack.
      CacheIntrinsicContentLogicalHeightForFlexItem(logicalHeight);

      logicalHeight += BorderAndPaddingLogicalHeight();
    }

    return RenderBox::ComputeLogicalHeight(logicalHeight, logicalTop);
  }

  void RenderTextControl::HitInnerTextElement(HitTestResult &result, const LayoutPoint &pointInContainer,
                                              const LayoutPoint &accumulatedOffset) noexcept
  {
    auto innerText = InnerTextElement();
    if (!innerText->Renderer())
    {
      return;
    }

    LayoutPoint adjustedLocation = accumulatedOffset + Location();
    LayoutPoint localPoint = pointInContainer
                             - ToLayoutSize(adjustedLocation + innerText->GetRenderBox()->Location())
                             + ToLayoutSize(GetScrollPosition());
    result.SetInnerNode(innerText.get());
    result.SetInnerNonSharedNode(innerText.get());
    result.SetLocalPoint(localPoint);
  }

  float RenderTextControl::GetAverageCharWidth() noexcept
  {
    float width;
    if (Style().GetFontCascade().FastAverageCharWidthIfAvailable(width))
    {
      return width;
    }

    const auto &font = Style().GetFontCascade();
    auto textRun = ConstructTextRun(u8"0", Style(), ExpansionBehavior::AllowRightOnly());
    return font.Width(textRun);
  }

  float RenderTextControl::ScaleEmToUnits(int32 x) const noexcept
  {
    // This matches the unitsPerEm value for MS Shell Dlg and Courier New from the "head" font table.
    float unitsPerEm = 2048.0f;
    return std::roundf(Style().GetFontCascade().Size() * x / unitsPerEm);
  }

  void RenderTextControl::ComputeIntrinsicLogicalWidths(LayoutUnit &minLogicalWidth,
                                                        LayoutUnit &maxLogicalWidth) const noexcept
  {
    if (Style().FieldSizing() == css::computed::FieldSizing::Content)
    {
      return RenderBlockFlow::ComputeIntrinsicLogicalWidths(minLogicalWidth, maxLogicalWidth);
    }

    if (ShouldApplySizeOrInlineSizeContainment())
    {
      if (auto width = ExplicitIntrinsicInnerLogicalWidth())
      {
        minLogicalWidth = *width;
        maxLogicalWidth = *width;
      }
      return;
    }
    // Use average character width. Matches IE.
    maxLogicalWidth =
      PreferredContentLogicalWidth(const_cast<RenderTextControl *>(this)->GetAverageCharWidth());
    maxLogicalWidth = LayoutUnit(RenderTheme::Singleton().AdjustedMaximumLogicalWidthForControl(
      Style(), TextFormControlElement(), maxLogicalWidth.ToFloat()));

    auto &logicalWidth = Style().LogicalWidth();
    if (logicalWidth.IsCalculated())
    {
      minLogicalWidth =
        std::max(0_lu, css::ToUsed<LayoutUnit>(logicalWidth, 0_lu, Style().UsedZoomForLength()));
    }
    else if (!logicalWidth.IsPercent())
    {
      minLogicalWidth = maxLogicalWidth;
    }
  }

  void RenderTextControl::ComputePreferredLogicalWidths() noexcept
  {
    krys_debug_assert(NeedsPreferredLogicalWidthsUpdate());
    if (Style().FieldSizing() == css::computed::FieldSizing::Content)
    {
      RenderBlockFlow::ComputePreferredLogicalWidths();
      return;
    }

    _minPreferredLogicalWidth = 0_lu;
    _maxPreferredLogicalWidth = 0_lu;

    if (auto fixedLogicalWidth = Style().LogicalWidth().TryFixed();
        fixedLogicalWidth && fixedLogicalWidth->IsPositiveOrZero())
    {
      _minPreferredLogicalWidth = _maxPreferredLogicalWidth = AdjustContentBoxLogicalWidthForBoxSizing(
        LayoutUnit {fixedLogicalWidth->ResolveZoom(Style().UsedZoomForLength())});
    }
    else
    {
      ComputeIntrinsicLogicalWidths(_minPreferredLogicalWidth, _maxPreferredLogicalWidth);
    }

    RenderBox::ComputePreferredLogicalWidths(Style().LogicalMinWidth(), Style().LogicalMaxWidth(),
                                             BorderAndPaddingLogicalWidth());

    ClearNeedsPreferredWidthsUpdate();
  }

  void RenderTextControl::LayoutExcludedChildren(RelayoutChildren relayoutChildren) noexcept
  {
    RenderBlockFlow::LayoutExcludedChildren(relayoutChildren);

    auto *placeholder = TextFormControlElement().PlaceholderElement();
    if (!placeholder)
    {
      return;
    }

    auto *placeholderRenderer = placeholder->Renderer();
    if (!placeholderRenderer)
    {
      return;
    }

    placeholderRenderer->SetIsExcludedFromNormalLayout(true);

    if (Style().FieldSizing() == css::computed::FieldSizing::Content)
    {
      // In order to take placeholder height into account while computing the size of the input box, we need
      // to layout the placeholder too (which is how excluded content normally works).
      placeholderRenderer->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      placeholderRenderer->LayoutIfNeeded();
    }

    if (relayoutChildren == RelayoutChildren::Yes)
    {
      // The markParents arguments should be false because this function is
      // called from layout() of the parent and the placeholder layout doesn't
      // affect the parent layout.
      placeholderRenderer->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
    }
  }

  RenderTextControlInnerContainer::RenderTextControlInnerContainer(Element &element,
                                                                   css::ComputedStyle &&style) noexcept
      : RenderFlexibleBox(Type::TextControlInnerContainer, element, krys::move(style))
  {
  }

  RenderTextControlInnerContainer::~RenderTextControlInnerContainer() noexcept = default;
}
