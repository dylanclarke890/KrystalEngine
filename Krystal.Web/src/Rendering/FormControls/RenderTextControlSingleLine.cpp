/**
 * Copyright (C) 2006-2023 Apple Inc. All rights reserved.
 *           (C) 2008 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (C) 2010-2014 Google Inc. All rights reserved.
 * Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies).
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

#include "Krystal.Web/Rendering/FormControls/RenderTextControlSingleLine.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Html/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestLocation.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/LayoutScope.hpp"
#include <cmath>

namespace krys::web
{
  namespace
  {
    void ResetOverriddenHeight(RenderBox *box, const RenderObject *ancestor) noexcept
    {
      krys_debug_assert(box != ancestor);
      if (!box || box->Style().LogicalHeight().IsAuto())
      {
        return; // Null box or its height was not overridden.
      }
      box->MutableStyle().SetLogicalHeight(css::keywords::Auto {});
      for (RenderObject *renderer = box; renderer != ancestor; renderer = renderer->Parent())
      {
        krys_debug_assert(renderer);
        renderer->SetNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      }
    }
  }

  RenderTextControlSingleLine::RenderTextControlSingleLine(Type type, HTMLInputElement &element,
                                                           css::ComputedStyle &&style) noexcept
      : RenderTextControl(type, element, krys::move(style))
  {
    krys_debug_assert(IsRenderTextControlSingleLine());
  }

  RenderTextControlSingleLine::~RenderTextControlSingleLine() noexcept = default;

  HTMLElement *RenderTextControlSingleLine::ContainerElement() const noexcept
  {
    return InputElement().ContainerElement();
  }

  HTMLElement *RenderTextControlSingleLine::InnerBlockElement() const noexcept
  {
    return InputElement().InnerBlockElement();
  }

  HTMLElement *RenderTextControlSingleLine::InnerSpinButtonElement() const noexcept
  {
    return InputElement().InnerSpinButtonElement();
  }

  void RenderTextControlSingleLine::Layout() noexcept
  {
    // FIXME: We should remove the height-related hacks in layout() and
    // styleDidChange(). We need them because we want to:
    // - Center the inner elements vertically if the input height is taller than
    //   the intrinsic height of the inner elements.
    // - Shrink the heights of the inner elements if the input height is smaller
    //   than the intrinsic heights of the inner elements.
    // - Make the height of the container element equal to the intrinsic height of
    //   the inner elements when the field has a strong password button.
    //
    // We don't honor padding and borders for textfields without decorations
    // and type=search if the text height is taller than the contentBoxHeight()
    // because of compability.

    auto innerText = InnerTextElement();
    RenderTextControlInnerBlock *innerTextRenderer = innerText ? innerText->Renderer() : nullptr;
    RenderBox *innerBlockRenderer = InnerBlockElement() ? InnerBlockElement()->GetRenderBox() : nullptr;
    HTMLElement *container = ContainerElement();
    RenderBox *containerRenderer = container ? container->GetRenderBox() : nullptr;

    // To ensure consistency between layouts, we need to reset any conditionally overridden height.
    ResetOverriddenHeight(innerTextRenderer, this);
    ResetOverriddenHeight(innerBlockRenderer, this);
    ResetOverriddenHeight(containerRenderer, this);

    // Save the old size of the inner text (if we have one) as we will need to layout the placeholder
    // and update selection if it changes. One way the size may change is if text decorations are
    // toggled. For example, hiding and showing the caps lock indicator will cause a size change.
    LayoutSize oldInnerTextSize;
    if (innerTextRenderer)
    {
      oldInnerTextSize = innerTextRenderer->Size();
    }

    {
      auto scope = LayoutScope {*this};
      RenderBlockFlow::LayoutBlock(RelayoutChildren::No);
    }

    // Set the text block height
    LayoutUnit inputContentBoxLogicalHeight = LogicalHeight() - BorderAndPaddingLogicalHeight();
    LayoutUnit logicalHeightLimit = LogicalHeight();
    LayoutUnit innerTextLogicalHeight;
    if (innerTextRenderer)
    {
      innerTextLogicalHeight = innerTextRenderer->LogicalHeight();
    }

    auto shrinkInnerTextRendererIfNeeded = [&]
    {
      if (!innerTextRenderer || innerTextLogicalHeight <= logicalHeightLimit)
      {
        return;
      }
      // Let the simple (non-container based) inner text overflow (and clip) to be able to center it.
      if (!containerRenderer)
      {
        return;
      }

      if (inputContentBoxLogicalHeight != innerTextLogicalHeight)
      {
        SetNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      }

      // The computed heights don't include the zoom the layout heights have.
      innerTextRenderer->MutableStyle().SetLogicalHeight(css::computed::PreferredSize::Fixed {
        inputContentBoxLogicalHeight.ToFloat() / innerTextRenderer->Style().UsedZoomForLength().Value});
      innerTextRenderer->SetNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      if (innerBlockRenderer)
      {
        innerBlockRenderer->MutableStyle().SetLogicalHeight(css::computed::PreferredSize::Fixed {
          inputContentBoxLogicalHeight.ToFloat() / innerBlockRenderer->Style().UsedZoomForLength().Value});
        innerBlockRenderer->SetNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      }
      innerTextLogicalHeight = inputContentBoxLogicalHeight;
    };
    shrinkInnerTextRendererIfNeeded();

    // The container might be taller because of decoration elements.
    if (containerRenderer)
    {
      containerRenderer->LayoutIfNeeded();
      LayoutUnit containerLogicalHeight = containerRenderer->LogicalHeight();

      // FIXME: The strong password AutoFill button's height, with autofill.
      auto usedZoomForLength = containerRenderer->Style().UsedZoomForLength().Value;
      if (containerLogicalHeight > logicalHeightLimit)
      {
        containerRenderer->MutableStyle().SetLogicalHeight(
          css::computed::PreferredSize::Fixed {logicalHeightLimit.ToFloat() / usedZoomForLength});
        SetNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      }
      else if (containerRenderer->LogicalHeight() < ContentBoxLogicalHeight())
      {
        containerRenderer->MutableStyle().SetLogicalHeight(
          css::computed::PreferredSize::Fixed {ContentBoxLogicalHeight().ToFloat() / usedZoomForLength});
        SetNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      }
      else
      {
        containerRenderer->MutableStyle().SetLogicalHeight(
          css::computed::PreferredSize::Fixed {containerLogicalHeight.ToFloat() / usedZoomForLength});
      }
    }

    // If we need another layout pass, we have changed one of children's height so we need to relayout them.
    if (NeedsLayout())
    {
      auto scope = LayoutScope {*this};
      RenderBlockFlow::LayoutBlock(RelayoutChildren::Yes);
    }

    // Center the child block in the block progression direction (vertical centering for horizontal text
    // fields).
    auto centerRendererIfNeeded = [&](RenderBox &renderer)
    {
      auto height = [&]
      {
        if (auto *blockFlow = DynamicDowncast<RenderBlockFlow>(renderer))
        {
          if (auto lineBox = inline_iterator::FirstLineBoxFor(*blockFlow))
          {
            return LayoutUnit {std::max(lineBox->LogicalHeight(), lineBox->ContentLogicalHeight())};
          }
        }
        return renderer.LogicalHeight();
      }();
      auto contentBoxHeight = ContentBoxLogicalHeight();
      if (contentBoxHeight == height)
      {
        return;
      }
      renderer.SetLogicalTop(renderer.LogicalTop() + (contentBoxHeight / 2 - height / 2));
    };
    if (!container && innerTextRenderer)
    {
      centerRendererIfNeeded(*innerTextRenderer);
    }
    else if (container && containerRenderer)
    {
      centerRendererIfNeeded(*containerRenderer);
    }

    bool innerTextSizeChanged = innerTextRenderer && innerTextRenderer->Size() != oldInnerTextSize;

    HTMLElement *placeholderElement = InputElement().PlaceholderElement();
    if (RenderBox *placeholderBox = placeholderElement ? placeholderElement->GetRenderBox() : nullptr)
    {
      auto innerTextWidth = LayoutUnit {};
      auto usedZoomForLength = placeholderBox->Style().UsedZoomForLength().Value;
      if (innerTextRenderer)
      {
        innerTextWidth = innerTextRenderer->LogicalWidth();
      }
      placeholderBox->MutableStyle().SetWidth(css::computed::PreferredSize::Fixed {
        (innerTextWidth - placeholderBox->HorizontalBorderAndPaddingExtent()).ToFloat() / usedZoomForLength});
      bool neededLayout = placeholderBox->NeedsLayout();
      bool placeholderBoxHadLayout = placeholderBox->EverHadLayout();
      if (innerTextSizeChanged)
      {
        // The caps lock indicator was hidden. Layout the placeholder. Its layout does not affect its parent.
        placeholderBox->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      }
      placeholderBox->LayoutIfNeeded();
      auto placeholderTopLeft = containerRenderer ? containerRenderer->Location() : LayoutPoint {};
      auto *innerBlockBox = InnerBlockElement() ? InnerBlockElement()->GetRenderBox() : nullptr;
      if (innerBlockBox)
      {
        placeholderTopLeft += ToLayoutSize(innerBlockBox->Location());
      }
      if (innerTextRenderer)
      {
        placeholderTopLeft += ToLayoutSize(innerTextRenderer->Location());
      }
      placeholderBox->SetLogicalLeft(placeholderTopLeft.X());
      // Here the container box indicates the renderer that the placeholder content is aligned with (no parent
      // and/or containing block relationship).
      RenderBox *containerBox = innerTextRenderer ? static_cast<RenderBox *>(innerTextRenderer)
                                : innerBlockBox   ? innerBlockBox
                                                  : containerRenderer;
      if (containerBox)
      {
        auto placeholderHeight = [&]
        {
          if (auto *blockFlow = DynamicDowncast<RenderBlockFlow>(*placeholderBox))
          {
            if (auto placeholderLineBox = inline_iterator::FirstLineBoxFor(*blockFlow))
            {
              return LayoutUnit {
                std::max(placeholderLineBox->LogicalHeight(), placeholderLineBox->ContentLogicalHeight())};
            }
          }
          return placeholderBox->LogicalHeight();
        };
        // Center vertical align the placeholder content.
        auto logicalTop =
          placeholderTopLeft.Y() + (containerBox->LogicalHeight() / 2 - placeholderHeight() / 2);
        placeholderBox->SetLogicalTop(logicalTop);
      }
      if (!placeholderBoxHadLayout && placeholderBox->CheckForRepaintDuringLayout())
      {
        // This assumes a shadow tree without floats. If floats are added, the
        // logic should be shared with RenderBlock::layoutBlockChild.
        placeholderBox->Repaint();
      }
      // The placeholder gets layout last, after the parent text control and its other children,
      // so in order to get the correct overflow from the placeholder we need to recompute it now.
      if (neededLayout)
      {
        ComputeOverflow(ClientLogicalBottom());
      }
    }

    if (innerTextSizeChanged && GetDocument().Selection().IsFocusedAndActive()
        && GetDocument().FocusedElement() == &InputElement())
    {
      // The caps lock indicator was hidden or shown. If it is now visible then it may be occluding
      // the current selection (say, the caret was after the last character in the text field).
      // Schedule an update and reveal of the current selection.
      // FIXME: Revealing the selection after the update (RevealSelectionAfterUpdate::Forced).
      GetDocument().Selection().SetNeedsSelectionUpdate();
    }
  }

  bool RenderTextControlSingleLine::NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                                                const HitTestLocation &locationInContainer,
                                                const LayoutPoint &accumulatedOffset,
                                                HitTestAction hitTestAction) noexcept
  {
    if (!RenderTextControl::NodeAtPoint(request, result, locationInContainer, accumulatedOffset,
                                        hitTestAction))
    {
      return false;
    }

    // Say that we hit the inner text element if
    //  - we hit a node inside the inner text element,
    //  - we hit the <input> element (e.g. we're over the border or padding), or
    //  - we hit regions not in any decoration buttons.
    HTMLElement *container = ContainerElement();
    auto innerText = InnerTextElement();
    if ((innerText && dom::TreeQueries::IsDescendant(*result.InnerNode(), *innerText))
        || result.InnerNode() == &InputElement() || (container && container == result.InnerNode()))
    {
      LayoutPoint pointInParent = locationInContainer.Point();
      if (container && InnerBlockElement())
      {
        if (InnerBlockElement()->GetRenderBox())
        {
          pointInParent -= ToLayoutSize(InnerBlockElement()->GetRenderBox()->Location());
        }
        if (container->GetRenderBox())
        {
          pointInParent -= ToLayoutSize(container->GetRenderBox()->Location());
        }
      }
      HitInnerTextElement(result, pointInParent, accumulatedOffset);
    }
    return true;
  }

  void RenderTextControlSingleLine::StyleDidChange(css::StyleDifference diff,
                                                   const css::ComputedStyle *oldStyle) noexcept
  {
    RenderTextControl::StyleDidChange(diff, oldStyle);

    // We may have set the width and the height in the old style in layout().
    // Reset them now to avoid getting a spurious layout hint.
    HTMLElement *innerBlock = InnerBlockElement();
    if (auto *innerBlockRenderer = innerBlock ? innerBlock->Renderer() : nullptr)
    {
      innerBlockRenderer->MutableStyle().SetHeight(css::keywords::Auto {});
      innerBlockRenderer->MutableStyle().SetWidth(css::keywords::Auto {});
    }
    HTMLElement *container = ContainerElement();
    if (auto *containerRenderer = container ? container->Renderer() : nullptr)
    {
      containerRenderer->MutableStyle().SetHeight(css::keywords::Auto {});
      containerRenderer->MutableStyle().SetWidth(css::keywords::Auto {});
    }
    if (diff == css::StyleDifferenceResult::Layout)
    {
      if (auto *innerTextRenderer = InnerTextElement()->Renderer())
      {
        innerTextRenderer->SetNeedsLayout(RenderObjectMarkingBehavior::MarkContainingBlockChain);
      }
      if (auto *placeholder = InputElement().PlaceholderElement())
      {
        if (placeholder->Renderer())
        {
          placeholder->Renderer()->SetNeedsLayout(RenderObjectMarkingBehavior::MarkContainingBlockChain);
        }
      }
    }
    SetHasNonVisibleOverflow(false);
  }

  bool RenderTextControlSingleLine::HasControlClip() const noexcept
  {
    auto shouldClipInnerContent = [&]
    {
      // Apply control clip for text fields with decorations.
      RenderBox *innerRenderBox = nullptr;
      if (auto *containerElement = InputElement().ContainerElement())
      {
        innerRenderBox = containerElement->GetRenderBox();
      }

      if (!innerRenderBox && InputElement().PlaceholderElement())
      {
        innerRenderBox = InputElement().PlaceholderElement()->GetRenderBox();
      }

      if (!innerRenderBox && InputElement().InnerTextElement())
      {
        innerRenderBox = InputElement().InnerTextElement()->GetRenderBox();
      }

      return !!innerRenderBox;
    };
    return shouldClipInnerContent();
  }

  LayoutRect RenderTextControlSingleLine::ControlClipRect(const LayoutPoint &additionalOffset) const noexcept
  {
    krys_debug_assert(HasControlClip());
    auto clipRect = PaddingBoxRect();
    if (auto *containerElementRenderer = ContainerElement() ? ContainerElement()->GetRenderBox() : nullptr)
    {
      clipRect = UnionRect(clipRect, containerElementRenderer->FrameRect());
    }
    clipRect.MoveBy(additionalOffset);
    return clipRect;
  }

  bool RenderTextControlSingleLine::InnerTextElementHasNonVisibleOverflow() const noexcept
  {
    if (auto innerTextElement = InnerTextElement(); innerTextElement && innerTextElement->Renderer())
    {
      return innerTextElement->Renderer()->HasNonVisibleOverflow();
    }
    return false;
  }

  float RenderTextControlSingleLine::GetAverageCharWidth() noexcept
  {
    // Since Lucida Grande is the default font, we want this to match the width
    // of MS Shell Dlg, the default font for textareas in Firefox, Safari Win and
    // IE for some encodings (in IE, the default font is encoding specific).
    // 901 is the avgCharWidth value in the OS/2 table for MS Shell Dlg.
    if (Style().GetFontCascade().FirstFamily() == u8"Lucida Grande")
    {
      return ScaleEmToUnits(901);
    }

    return RenderTextControl::GetAverageCharWidth();
  }

  LayoutUnit RenderTextControlSingleLine::PreferredContentLogicalWidth(float charWidth) const noexcept
  {
    int32 factor = 0;
    bool includesDecoration = InputElement().SizeShouldIncludeDecoration(factor);
    if (factor <= 0)
    {
      factor = 20;
    }

    LayoutUnit result = LayoutUnit::FromFloatCeil(charWidth * factor);

    float maxCharWidth = 0.f;

    const auto &family = Style().GetFontCascade().FirstFamily();
    // Since Lucida Grande is the default font, we want this to match the width
    // of MS Shell Dlg, the default font for textareas in Firefox, Safari Win and
    // IE for some encodings (in IE, the default font is encoding specific).
    // 4027 is the (xMax - xMin) value in the "head" font table for MS Shell Dlg.
    if (family == u8"Lucida Grande")
    {
      maxCharWidth = ScaleEmToUnits(4'027);
    }
    else if (Style().GetFontCascade().HasValidAverageCharWidth())
    {
      maxCharWidth = std::roundf(Style().GetFontCascade().PrimaryFont()->MaxCharWidth());
    }

    // For text inputs, IE adds some extra width.
    if (maxCharWidth > 0.f)
    {
      result += maxCharWidth - charWidth;
    }

    if (includesDecoration)
    {
      result += InputElement().DecorationWidth(result.ToFloat());
    }

    if (auto innerText = InnerTextElement())
    {
      if (auto *innerRenderer = innerText->Renderer())
      {
        result += innerRenderer->EndPaddingWidthForCaret();
      }
    }

    return result;
  }

  LayoutUnit
    RenderTextControlSingleLine::ComputeControlLogicalHeight(LayoutUnit lineHeight,
                                                             LayoutUnit nonContentHeight) const noexcept
  {
    return lineHeight + nonContentHeight;
  }

  void RenderTextControlSingleLine::Autoscroll(const PointI &position) noexcept
  {
    auto *renderer = InnerTextElement()->Renderer();
    if (!renderer)
    {
      return;
    }
    if (auto *layer = renderer->Layer())
    {
      layer->Autoscroll(position);
    }
  }

  int32 RenderTextControlSingleLine::ScrollWidth() const noexcept
  {
    if (auto innerText = InnerTextElement())
    {
      if (auto *innerTextRenderer = innerText->Renderer())
      {
        // Adjust scrollWidth to inculde input element horizontal paddings and decoration width.
        auto adjustment = ClientWidth() - innerTextRenderer->ClientWidth();
        return innerTextRenderer->ScrollWidth() + adjustment.ToInt();
      }
    }
    return RenderBlockFlow::ScrollWidth();
  }

  int32 RenderTextControlSingleLine::ScrollHeight() const noexcept
  {
    if (auto innerText = InnerTextElement())
    {
      if (auto *innerTextRenderer = innerText->Renderer())
      {
        // Adjust scrollHeight to inculde input element vertical paddings and decoration height.
        auto adjustment = ClientHeight() - innerTextRenderer->ClientHeight();
        return innerTextRenderer->ScrollHeight() + adjustment.ToInt();
      }
    }
    return RenderBlockFlow::ScrollHeight();
  }

  int32 RenderTextControlSingleLine::ScrollLeft() const noexcept
  {
    if (auto innerTextElement = InnerTextElement(); innerTextElement && innerTextElement->Renderer())
    {
      return innerTextElement->Renderer()->ScrollLeft();
    }
    return RenderBlockFlow::ScrollLeft();
  }

  int32 RenderTextControlSingleLine::ScrollTop() const noexcept
  {
    if (auto innerTextElement = InnerTextElement(); innerTextElement && innerTextElement->Renderer())
    {
      return innerTextElement->Renderer()->ScrollTop();
    }
    return RenderBlockFlow::ScrollTop();
  }

  void RenderTextControlSingleLine::SetScrollLeft(int32 newLeft, const ScrollPositionChangeOptions &) noexcept
  {
    if (auto innerTextElement = InnerTextElement())
    {
      innerTextElement->SetScrollLeft(newLeft);
    }
  }

  void RenderTextControlSingleLine::SetScrollTop(int32 newTop, const ScrollPositionChangeOptions &) noexcept
  {
    if (auto innerTextElement = InnerTextElement())
    {
      innerTextElement->SetScrollTop(newTop);
    }
  }

  void RenderTextControlSingleLine::SetScrollPosition(const ScrollPosition &position,
                                                      const ScrollPositionChangeOptions &options) noexcept
  {
    if (auto innerTextElement = InnerTextElement(); innerTextElement && innerTextElement->Renderer())
    {
      innerTextElement->Renderer()->SetScrollPosition(position, options);
    }
  }

  bool RenderTextControlSingleLine::Scroll(ScrollDirection direction, ScrollGranularity granularity,
                                           uint32 stepCount, Element **stopElement,
                                           ScrollIsAnimated animated) noexcept
  {
    auto *renderer = InnerTextElement()->Renderer();
    if (!renderer)
    {
      return false;
    }
    auto *scrollableArea = renderer->Layer() ? renderer->Layer()->GetScrollableArea() : nullptr;
    if (scrollableArea && scrollableArea->Scroll(direction, granularity, stepCount, animated))
    {
      return true;
    }
    return RenderBlockFlow::Scroll(direction, granularity, stepCount, stopElement, animated);
  }

  bool RenderTextControlSingleLine::LogicalScroll(ScrollLogicalDirection direction,
                                                  ScrollGranularity granularity, uint32 stepCount,
                                                  Element **stopElement, ScrollIsAnimated animated) noexcept
  {
    auto *layer = InnerTextElement()->Renderer()->Layer();
    auto *scrollableArea = layer ? layer->GetScrollableArea() : nullptr;
    if (scrollableArea
        && scrollableArea->Scroll(
          LogicalToPhysical(direction, GetWritingMode().IsHorizontal(), GetWritingMode().IsBlockFlipped()),
          granularity, stepCount, animated))
    {
      return true;
    }
    return RenderBlockFlow::LogicalScroll(direction, granularity, stepCount, stopElement, animated);
  }

  HTMLInputElement &RenderTextControlSingleLine::InputElement() const noexcept
  {
    return Downcast<HTMLInputElement>(RenderTextControl::TextFormControlElement());
  }

  RenderTextControlInnerBlock *RenderTextControlSingleLine::InnerTextRenderer() const noexcept
  {
    auto innerText = InnerTextElement();
    return innerText ? innerText->Renderer() : nullptr;
  }

  RenderTextControlInnerBlock::RenderTextControlInnerBlock(Element &element,
                                                           css::ComputedStyle &&style) noexcept
      : RenderBlockFlow(Type::TextControlInnerBlock, element, krys::move(style))
  {
    krys_debug_assert(IsRenderTextControlInnerBlock());
  }

  RenderTextControlInnerBlock::~RenderTextControlInnerBlock() noexcept = default;

  bool RenderTextControlInnerBlock::CanBeProgramaticallyScrolled() const noexcept
  {
    // FIXME: Not with a strong password AutoFill button (hasAutofillStrongPasswordButton), with autofill.
    return true;
  }
}
