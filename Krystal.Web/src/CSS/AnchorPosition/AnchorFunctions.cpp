/*
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/AnchorPosition/AnchorFunctions.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorGeometry.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/Fragmentation/RenderFragmentedFlow.hpp"
#include "Krystal.Web/Rendering/PositionedLayoutConstraints.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>

namespace krys::web::css
{
  static BoxAxis MapInsetPropertyToPhysicalAxis(PropertyId id, const WritingMode writingMode) noexcept
  {
    switch (id)
    {
      case PropertyId::Left:
      case PropertyId::Right:            return BoxAxis::Horizontal;
      case PropertyId::Top:
      case PropertyId::Bottom:           return BoxAxis::Vertical;
      case PropertyId::InsetInlineStart:
      case PropertyId::InsetInlineEnd:   return MapAxisLogicalToPhysical(writingMode, LogicalBoxAxis::Inline);
      case PropertyId::InsetBlockStart:
      case PropertyId::InsetBlockEnd:    return MapAxisLogicalToPhysical(writingMode, LogicalBoxAxis::Block);
      default:                           krys_debug_assert(false); return BoxAxis::Horizontal;
    }
  }

  static LogicalBoxAxis MapInsetPropertyToLogicalAxis(PropertyId id, const WritingMode writingMode) noexcept
  {
    switch (id)
    {
      case PropertyId::Left:
      case PropertyId::Right:
        return writingMode.IsHorizontal() ? LogicalBoxAxis::Inline : LogicalBoxAxis::Block;
      case PropertyId::Top:
      case PropertyId::Bottom:
        return writingMode.IsHorizontal() ? LogicalBoxAxis::Block : LogicalBoxAxis::Inline;
      case PropertyId::InsetInlineStart:
      case PropertyId::InsetInlineEnd:   return LogicalBoxAxis::Inline;
      case PropertyId::InsetBlockStart:
      case PropertyId::InsetBlockEnd:    return LogicalBoxAxis::Block;
      default:                           krys_debug_assert(false); return LogicalBoxAxis::Inline;
    }
  }

  // Physical sides (left/right/top/bottom) can only be used in certain inset properties. "For example, left
  // is usable in left, right, or the logical inset properties that refer to the horizontal axis."
  /// @see https://drafts.csswg.org/css-anchor-position-1/#typedef-anchor-side
  static bool AnchorSideMatchesInsetProperty(KeywordId anchorSideID, BoxAxis physicalAxis) noexcept
  {
    switch (anchorSideID)
    {
      case KeywordId::Inside:
      case KeywordId::Outside:
      case KeywordId::Start:
      case KeywordId::End:
      case KeywordId::SelfStart:
      case KeywordId::SelfEnd:
      case KeywordId::Center:
      case KeywordId::Invalid: // percentage
        return true;
      case KeywordId::Top:
      case KeywordId::Bottom: return BoxAxis::Vertical == physicalAxis;
      case KeywordId::Left:
      case KeywordId::Right:  return BoxAxis::Horizontal == physicalAxis;
      default:                krys_debug_assert(false); return false;
    }
  }

  // The scroll position, truncated to whole pixels.
  static ScrollPosition TruncatedScrollPosition(LayoutPoint position) noexcept
  {
    return ScrollPosition {position.X().ToInt(), position.Y().ToInt()};
  }

  static ScrollPosition ConstrainedScrollPositionOfView(const FrameView &view) noexcept
  {
    return view.ConstrainedScrollPosition(
      TruncatedScrollPosition(view.ScrollPositionRespectingCustomFixedPosition()));
  }

  static LayoutSize OffsetFromAncestorContainer(const RenderElement &descendantContainer,
                                                const RenderElement &ancestorContainer) noexcept
  {
    LayoutSize offset;
    LayoutPoint referencePoint;
    const RenderElement *currentContainer = &descendantContainer;
    const RenderElement *maxContainer = &ancestorContainer;
    if (const auto *ancestorInline = DynamicDowncast<RenderInline>(&ancestorContainer))
    {
      maxContainer = ancestorInline->ContainingBlock();
    }
    do
    {
      const RenderElement *nextContainer = currentContainer->Container();
      krys_debug_assert(nextContainer); // This means we reached the top without finding container.
      if (!nextContainer)
      {
        break;
      }
      LayoutSize currentOffset = currentContainer->OffsetFromContainer(*nextContainer, referencePoint);

      if (const auto *boxContainer = DynamicDowncast<RenderBox>(*nextContainer))
      {
        // Clamp overscroll so we don't layout into it.
        if (boxContainer->HasPotentiallyScrollableOverflow())
        {
          currentOffset += boxContainer->GetScrollPosition() - boxContainer->ConstrainedScrollPosition();
        }
      }

      offset += currentOffset;
      referencePoint.Move(currentOffset);
      currentContainer = nextContainer;
    } while (currentContainer != maxContainer);

    if (const auto *descendantInline = DynamicDowncast<RenderInline>(&descendantContainer))
    {
      // RenderInline objects do not automatically account for their offset above, so we incorporate this
      // offset here.
      offset += ToLayoutSize(LayoutPoint(descendantInline->LinesBoundingBox().Location()));
    }
    if (descendantContainer.ContainingBlock() == ancestorContainer.ContainingBlock())
    {
      // Account for 'position: relative' inline containing blocks by shifting back down into them.
      if (const auto *ancestorInline = DynamicDowncast<RenderInline>(&ancestorContainer))
      {
        offset -= ToLayoutSize(ancestorInline->FirstInlineBoxTopLeft()); // FIXME: Handle RTL.
      }
    }

    if (const auto *ancestorBox =
          DynamicDowncast<RenderBox>(ancestorContainer)) // Zero out containing block scroll position.
    {
      offset += ToLayoutSize(LayoutPoint(ancestorBox->ConstrainedScrollPosition()));
    }

    return offset;
  }

  static LayoutRect BoundingRectForFragmentedAnchor(const RenderBoxModelObject &anchorBox,
                                                    const RenderElement &containingBlock,
                                                    const RenderFragmentedFlow &fragmentedFlow) noexcept
  {
    // Compute the bounding box of the fragments. Location is relative to the fragmented flow.
    const auto *anchorRenderBox = DynamicDowncast<RenderBox>(&anchorBox);
    if (!anchorRenderBox)
    {
      anchorRenderBox = anchorBox.ContainingBlock();
    }
    LayoutPoint offsetRelativeToFragmentedFlow =
      fragmentedFlow.MapFromLocalToFragmentedFlow(anchorRenderBox, {}).Location();
    auto unfragmentedBorderBox = anchorBox.BorderBoundingBox();
    unfragmentedBorderBox.MoveBy(offsetRelativeToFragmentedFlow);
    fragmentedFlow.FlipForWritingMode(unfragmentedBorderBox); // Convert to RenderLayer coords.
    auto fragmentsBoundingBox = fragmentedFlow.FragmentsBoundingBox(unfragmentedBorderBox);
    fragmentedFlow.FlipForWritingMode(fragmentsBoundingBox); // Convert to RenderBox coords.

    // Now convert to physical coordinates (top/left origin) and walk up. RenderFragmentedFlow doesn't have a
    // usable frame rect, so use its container's content rect.
    const auto *fragmentedFlowContainer = fragmentedFlow.ContainingBlock();
    if (!fragmentedFlowContainer)
    {
      krys_debug_assert(false);
      return fragmentsBoundingBox;
    }
    auto fragmentedFlowRect = fragmentedFlowContainer->ContentBoxRect();
    if (fragmentedFlow.GetWritingMode().IsBlockFlipped())
    {
      if (fragmentedFlow.GetWritingMode().IsHorizontal())
      {
        fragmentsBoundingBox.SetY(fragmentedFlowRect.Height() - fragmentsBoundingBox.MaxY());
      }
      else
      {
        fragmentsBoundingBox.SetX(fragmentedFlowRect.Width() - fragmentsBoundingBox.MaxX());
      }
    }
    fragmentsBoundingBox.MoveBy(fragmentedFlowRect.Location());

    // StyleChange the location to be relative to the anchor's containing block.
    if (fragmentedFlowContainer != &containingBlock)
    {
      fragmentsBoundingBox.Move(OffsetFromAncestorContainer(*fragmentedFlowContainer, containingBlock));
    }

    return fragmentsBoundingBox;
  }

  // This computes the top left location, physical width, and physical height of the specified anchor element.
  // The location is computed relative to the specified containing block.
  LayoutRect ComputeAnchorRectRelativeToContainingBlock(const RenderBoxModelObject &anchorBox,
                                                        const RenderElement &containingBlock,
                                                        const RenderBox &anchoredBox) noexcept
  {
    // Fragmented flows are a little tricky to deal with. One example of a fragmented flow is a block anchor
    // element that is "fragmented" or split across multiple columns as a result of multi-column layout. In
    // this case, we need to compute "the axis-aligned bounding rectangle of the fragments' border boxes" and
    // make that our anchorHeight/Width. We also need to adjust the anchor's top left location to match that
    // of the bounding box instead of the first fragment.
    if (auto *fragmentedFlow = anchorBox.EnclosingFragmentedFlow();
        fragmentedFlow && fragmentedFlow->IsDescendantOf(&containingBlock))
    {
      return BoundingRectForFragmentedAnchor(anchorBox, containingBlock, *fragmentedFlow);
    }

    auto anchorWidth = anchorBox.OffsetWidth();
    auto anchorHeight = anchorBox.OffsetHeight();
    auto anchorLocation = ToLayoutPoint(OffsetFromAncestorContainer(anchorBox, containingBlock));

    if (&containingBlock == &containingBlock.View() && anchoredBox.IsFixedPositioned())
    {
      // Handle fixed positioning x scrolling anchor.
      bool isFixedAnchor = false;
      for (const RenderElement *box = &anchorBox; box && box != &containingBlock; box = box->Container())
      {
        if (box->IsFixedPositioned())
        {
          isFixedAnchor = true;
          break;
        }
      }
      if (!isFixedAnchor)
      {
        auto &view = anchorBox.View().FrameView();
        anchorLocation.MoveBy(-LayoutPoint(ConstrainedScrollPositionOfView(view)));
      }
    }

    if (const auto *containingBox = DynamicDowncast<RenderBox>(containingBlock))
    {
      if (css::computed::ShouldPlaceVerticalScrollbarOnLeft(containingBox->Style()))
      {
        anchorLocation.Move(-containingBox->VerticalScrollbarWidth(), 0);
      }
    }

    return LayoutRect(anchorLocation, LayoutSize(anchorWidth, anchorHeight));
  }

  static bool IsInsetPropertyContainerStartSide(PropertyId insetPropertyID,
                                                PositionedLayoutConstraints &constraints) noexcept
  {
    switch (insetPropertyID)
    {
      case PropertyId::Left:   return constraints.ContainingWritingMode().IsAnyLeftToRight();
      case PropertyId::Right:  return !constraints.ContainingWritingMode().IsAnyLeftToRight();
      case PropertyId::Top:    return constraints.ContainingWritingMode().IsAnyTopToBottom();
      case PropertyId::Bottom: return !constraints.ContainingWritingMode().IsAnyTopToBottom();
      case PropertyId::InsetInlineStart:
        return !constraints.SelfWritingMode().IsInlineOpposing(constraints.ContainingWritingMode());
      case PropertyId::InsetInlineEnd:
        return constraints.SelfWritingMode().IsInlineOpposing(constraints.ContainingWritingMode());
      case PropertyId::InsetBlockStart:
        return !constraints.SelfWritingMode().IsBlockOpposing(constraints.ContainingWritingMode());
      case PropertyId::InsetBlockEnd:
        return constraints.SelfWritingMode().IsBlockOpposing(constraints.ContainingWritingMode());
      default: krys_debug_assert(false); return true;
    }
  }

  static PropertyId GetOppositeInset(PropertyId propertyID) noexcept
  {
    switch (propertyID)
    {
      case PropertyId::Left:             return PropertyId::Right;
      case PropertyId::Right:            return PropertyId::Left;
      case PropertyId::Top:              return PropertyId::Bottom;
      case PropertyId::Bottom:           return PropertyId::Top;

      case PropertyId::InsetInlineStart: return PropertyId::InsetInlineEnd;
      case PropertyId::InsetInlineEnd:   return PropertyId::InsetInlineStart;
      case PropertyId::InsetBlockStart:  return PropertyId::InsetBlockEnd;
      case PropertyId::InsetBlockEnd:    return PropertyId::InsetBlockStart;

      default:                           krys_debug_assert(false); return PropertyId::InsetBlockStart;
    }
  }

  static Pair<PropertyId, bool>
    ApplyTryTacticsToInset(PropertyId propertyID, WritingMode writingMode,
                           const ComputedStyleBuilderPositionTryFallback &fallback) noexcept
  {
    bool isFlipped = false;
    for (auto tactic : fallback.Tactics)
    {
      switch (tactic)
      {
        case computed::PositionTryFallbackTactic::FlipInline:
          if (LogicalBoxAxis::Inline == MapInsetPropertyToLogicalAxis(propertyID, writingMode))
          {
            propertyID = GetOppositeInset(propertyID);
            isFlipped = true;
          }
          break;
        case computed::PositionTryFallbackTactic::FlipBlock:
          if (LogicalBoxAxis::Block == MapInsetPropertyToLogicalAxis(propertyID, writingMode))
          {
            propertyID = GetOppositeInset(propertyID);
            isFlipped = true;
          }
          break;
        case computed::PositionTryFallbackTactic::FlipX:
          if (BoxAxis::Horizontal == MapInsetPropertyToPhysicalAxis(propertyID, writingMode))
          {
            propertyID = GetOppositeInset(propertyID);
            isFlipped = true;
          }
          break;
        case computed::PositionTryFallbackTactic::FlipY:
          if (BoxAxis::Vertical == MapInsetPropertyToPhysicalAxis(propertyID, writingMode))
          {
            propertyID = GetOppositeInset(propertyID);
            isFlipped = true;
          }
          break;
        case computed::PositionTryFallbackTactic::FlipStart:
          propertyID = [&]
          {
            auto leftIsTop = writingMode.IsAnyLeftToRight() == writingMode.IsAnyTopToBottom();
            switch (propertyID)
            {
              case PropertyId::InsetInlineStart: return PropertyId::InsetBlockStart;
              case PropertyId::InsetInlineEnd:   return PropertyId::InsetBlockEnd;
              case PropertyId::InsetBlockStart:  return PropertyId::InsetInlineStart;
              case PropertyId::InsetBlockEnd:    return PropertyId::InsetInlineEnd;

              case PropertyId::Left:             return leftIsTop ? PropertyId::Top : PropertyId::Bottom;
              case PropertyId::Right:            return leftIsTop ? PropertyId::Bottom : PropertyId::Top;
              case PropertyId::Top:              return leftIsTop ? PropertyId::Left : PropertyId::Right;
              case PropertyId::Bottom:           return leftIsTop ? PropertyId::Right : PropertyId::Left;

              default:                           krys_debug_assert(false); return PropertyId::InsetBlockStart;
            }
          }();
          break;
      }
    }
    return {propertyID, isFlipped};
  }

  // "An anchor() function representing a valid anchor function resolves...to the <length> that would align
  // the edge of the positioned elements' inset-modified containing block corresponding to the property the
  // function appears in with the specified border edge of the target anchor element..."
  /// @see https://drafts.csswg.org/css-anchor-position-1/#anchor-pos
  static LayoutUnit
    ComputeInsetValue(PropertyId insetPropertyID, const RenderBoxModelObject &anchorBox,
                      const RenderBox &anchorPositionedRenderer, AnchorFunctionSide anchorSide,
                      const Maybe<ComputedStyleBuilderPositionTryFallback> &positionTryFallback) noexcept
  {
    auto writingMode = anchorPositionedRenderer.GetWritingMode();
    bool isFlipped = false;
    if (positionTryFallback)
    {
      std::tie(insetPropertyID, isFlipped) =
        ApplyTryTacticsToInset(insetPropertyID, writingMode, *positionTryFallback);
    }

    auto selfLogicalAxis = MapInsetPropertyToLogicalAxis(insetPropertyID, writingMode);
    PositionedLayoutConstraints constraints(anchorPositionedRenderer, selfLogicalAxis);

    auto anchorPercentage = [&]() -> double
    {
      if (const auto *anchorSideID = std::get_if<KeywordId>(&anchorSide))
      {
        switch (*anchorSideID)
        {
          case KeywordId::Center:    return 0.5;
          case KeywordId::Start:     return 0;
          case KeywordId::End:       return 1;
          case KeywordId::SelfStart: return constraints.IsOpposing() ? 1 : 0;
          case KeywordId::SelfEnd:   return constraints.IsOpposing() ? 0 : 1;

          case KeywordId::Top:       return constraints.ContainingWritingMode().IsAnyTopToBottom() ? 0 : 1;
          case KeywordId::Bottom:    return constraints.ContainingWritingMode().IsAnyTopToBottom() ? 1 : 0;
          case KeywordId::Left:      return constraints.ContainingWritingMode().IsAnyLeftToRight() ? 0 : 1;
          case KeywordId::Right:     return constraints.ContainingWritingMode().IsAnyLeftToRight() ? 1 : 0;

          case KeywordId::Inside:
            return IsInsetPropertyContainerStartSide(insetPropertyID, constraints) != isFlipped ? 0 : 1;
          case KeywordId::Outside:
            return IsInsetPropertyContainerStartSide(insetPropertyID, constraints) != isFlipped ? 1 : 0;

          default: krys_debug_assert(false); return 0;
        }
      }
      return std::get<double>(anchorSide);
    }();
    if (constraints.StartIsBefore() == isFlipped)
    {
      anchorPercentage = 1 - anchorPercentage;
    }

    const auto *containingBlock = anchorPositionedRenderer.Container();
    krys_debug_assert(containingBlock);
    auto anchorRect =
      ComputeAnchorRectRelativeToContainingBlock(anchorBox, *containingBlock, anchorPositionedRenderer);
    auto anchorRange = constraints.ExtractRange(anchorRect);

    auto anchorPosition = anchorRange.Min() + LayoutUnit(anchorRange.Size().ToDouble() * anchorPercentage);
    auto insetValue =
      IsInsetPropertyContainerStartSide(insetPropertyID, constraints) == constraints.StartIsBefore()
        ? anchorPosition - constraints.ContainingRange().Min()
        : constraints.ContainingRange().Max() - anchorPosition;
    return insetValue;
  }

  /// @brief The value of the inset property @p property that puts that edge of a box, whose writing mode is
  /// @p writingMode, at @p side of the anchor in @p geometry.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#anchor-pos
  static LayoutUnit InsetToAnchorSide(PropertyId property, const AnchoredGeometry &geometry,
                                      WritingMode writingMode, const AnchorFunctionSide &side,
                                      const Maybe<ComputedStyleBuilderPositionTryFallback> &fallback) noexcept
  {
    auto isFlipped = false;
    if (fallback)
    {
      std::tie(property, isFlipped) = ApplyTryTacticsToInset(property, writingMode, *fallback);
    }
    const auto isHorizontal = MapInsetPropertyToPhysicalAxis(property, writingMode) == BoxAxis::Horizontal;
    const auto startsAtMinimum = [=](WritingMode mode)
    {
      return isHorizontal ? mode.IsAnyLeftToRight() : mode.IsAnyTopToBottom();
    };
    const auto containerStartsAtMinimum = startsAtMinimum(geometry.ContainingWritingMode);
    const auto selfStartsAtMinimum = startsAtMinimum(writingMode);
    // Whether the property is that of the left or top edge.
    const auto isMinimumEdge = [&]
    {
      switch (property)
      {
        case PropertyId::Left:
        case PropertyId::Top:              return true;
        case PropertyId::Right:
        case PropertyId::Bottom:           return false;
        case PropertyId::InsetInlineStart:
        case PropertyId::InsetBlockStart:  return selfStartsAtMinimum;
        default:                           return !selfStartsAtMinimum;
      }
    }();
    // How far along the anchor it is, from the side the containing block starts at.
    auto fraction = [&]
    {
      const auto *keyword = std::get_if<KeywordId>(&side);
      if (!keyword)
      {
        return std::get<double>(side);
      }
      const auto isAtStartEdge = (isMinimumEdge == containerStartsAtMinimum) != isFlipped;
      switch (*keyword)
      {
        case KeywordId::Center:    return 0.5;
        case KeywordId::Start:     return 0.;
        case KeywordId::End:       return 1.;
        case KeywordId::SelfStart: return selfStartsAtMinimum == containerStartsAtMinimum ? 0. : 1.;
        case KeywordId::SelfEnd:   return selfStartsAtMinimum == containerStartsAtMinimum ? 1. : 0.;
        case KeywordId::Left:
        case KeywordId::Top:       return containerStartsAtMinimum ? 0. : 1.;
        case KeywordId::Right:
        case KeywordId::Bottom:    return containerStartsAtMinimum ? 1. : 0.;
        case KeywordId::Inside:    return isAtStartEdge ? 0. : 1.;
        case KeywordId::Outside:   return isAtStartEdge ? 1. : 0.;
        default:                   krys_debug_assert(false); return 0.;
      }
    }();
    if (isFlipped == containerStartsAtMinimum)
    {
      fraction = 1 - fraction;
    }
    const auto &area = geometry.Area;
    const auto &anchor = geometry.Anchor;
    const auto size = isHorizontal ? anchor.Width() : anchor.Height();
    const auto position = (isHorizontal ? anchor.X() : anchor.Y()) + LayoutUnit(size.ToDouble() * fraction);
    return isMinimumEdge ? position - (isHorizontal ? area.X() : area.Y())
                         : (isHorizontal ? area.MaxX() : area.MaxY()) - position;
  }

  // FIXME: The code should operate fully on host/pseudoElementIdentifier pairs and not use PseudoElements to
  // support pseudo-elements other than ::before/::after.
  static RefPtr<const web::Element>
    AnchorPositionedElementOrPseudoElement(ComputationContext &context) noexcept
  {
    const auto *element = context.GetElement();
    if (auto identifier = context.Style().GetPseudoElementIdentifier())
    {
      RefPtr<const web::Element> pseudoElement = element->PseudoElementIfExists(*identifier);
      return pseudoElement;
    }
    return ShareRefPtr(element);
  }

  static void AddAnchorFunctionScrollCompensatedAxis(ComputedStyle &style, const RenderBox &anchored,
                                                     const RenderBoxModelObject &anchor,
                                                     BoxAxis axis) noexcept
  {
    // @see https://drafts.csswg.org/css-anchor-position-1/#scroll
    // An absolutely positioned box abspos compensates for scroll in the horizontal or vertical axis if both
    // of the following conditions are true:
    // - abspos has a default anchor box.
    auto *defaultAnchor = DefaultAnchorForBox(anchored);
    if (!defaultAnchor)
    {
      return;
    }

    // - at least one anchor() function on abspos’s used inset properties in the axis refers to a target
    // anchor
    //   element with the same nearest scroll container ancestor as abspos’s default anchor box.
    if (defaultAnchor != &anchor
        && defaultAnchor->EnclosingScrollableContainer() != anchor.EnclosingScrollableContainer())
    {
      return;
    }

    auto axes = style.AnchorFunctionScrollCompensatedAxes();
    axes.Add(axis);
    style.SetAnchorFunctionScrollCompensatedAxes(axes);
  }

  static RefPtr<web::Element>
    FindAnchorForAnchorFunctionAndAttemptResolution(ComputationContext &context,
                                                    Maybe<computed::ScopedName> anchorNameArgument) noexcept
  {
    auto &style = context.Style();
    style.SetUsesAnchorFunctions();

    if (!context.AnchorPositionedStates())
    {
      return nullptr;
    }

    auto isValid = [&]
    {
      if (!context.GetElement())
      {
        return false;
      }

      // FIXME: Support remaining box generating pseudo-elements (like ::marker).
      auto pseudoElement = style.GetPseudoElementType();
      if (pseudoElement && *pseudoElement != css::PseudoElementType::Before
          && *pseudoElement != css::PseudoElementType::After)
      {
        return false;
      }

      return true;
    };

    if (!isValid())
    {
      return nullptr;
    }

    Ref<const web::Element> elementOrHost = ShareRef(*context.GetElement());

    // PseudoElement nodes are created on-demand by render tree builder so dont' work as keys here.
    auto &anchorPositionedStates = *context.AnchorPositionedStates();
    auto &stateSlot = anchorPositionedStates[{elementOrHost, style.GetPseudoElementIdentifier()}];
    if (!stateSlot)
    {
      stateSlot = CreateUnique<AnchorPositionedState>();
    }
    auto &anchorPositionedState = *stateSlot;

    auto scopedAnchorName = [&]
    {
      if (anchorNameArgument)
      {
        return *anchorNameArgument;
      }
      return DefaultAnchorName(style);
    };

    auto resolvedAnchorName = ResolvedScopedName::CreateFromScopedName(*elementOrHost, scopedAnchorName());

    // Collect anchor names that this element refers to in anchor() or anchor-size()
    bool isNewAnchorName = anchorPositionedState.AnchorNames.insert(resolvedAnchorName).second;

    // If anchor resolution has progressed past FindAnchors, and we pick up a new anchor name, set the stage
    // back to FindAnchors. This restarts the resolution process to resolve newly added names.
    if (isNewAnchorName)
    {
      anchorPositionedState.Stage = AnchorPositionResolutionStage::FindAnchors;
    }

    // An anchor() instance will be ready to be resolved when all referenced anchor-names have been mapped to
    // an actual anchor element in the DOM tree. At that point, we should also have layout information for the
    // anchor-positioned element alongside the anchors referenced by the anchor-positioned element. Until
    // then, we cannot resolve this anchor() instance.
    if (anchorPositionedState.Stage <= AnchorPositionResolutionStage::FindAnchors)
    {
      return nullptr;
    }

    auto anchorPositionedElement = AnchorPositionedElementOrPseudoElement(context);

    if (!anchorPositionedElement || !anchorPositionedElement->BoxStyle())
    {
      // Without a box, the procedure is finished.
      anchorPositionedState.Stage = AnchorPositionResolutionStage::Resolved;
      return nullptr;
    }

    // Anchor value may now be resolved using layout information

    RefPtr<web::Element> anchorElement;
    if (auto it = anchorPositionedState.AnchorElements.find(resolvedAnchorName);
        it != anchorPositionedState.AnchorElements.end())
    {
      anchorElement = ShareRefPtr(it->second.get());
    }
    if (!anchorElement)
    {
      // @see https://drafts.csswg.org/css-anchor-position-1/#valid-anchor-function
      anchorPositionedState.Stage = AnchorPositionResolutionStage::Resolved;

      return nullptr;
    }

    if (auto it = anchorPositionedStates.find(AnchorPositionedKeyOf(*anchorElement));
        it != anchorPositionedStates.end())
    {
      // Check if the anchor is itself anchor-positioned but hasn't been positioned yet.
      if (it->second->Stage < AnchorPositionResolutionStage::Positioned)
      {
        return nullptr;
      }
    }

    anchorPositionedState.Stage = AnchorPositionResolutionStage::Resolved;

    return anchorElement;
  }

  Maybe<double> EvaluateAnchorFunction(ComputationContext &context, Maybe<computed::ScopedName> elementName,
                                       AnchorFunctionSide side) noexcept
  {
    auto &style = context.Style();

    auto propertyID = context.CssPropertyId();

    // @see https://drafts.csswg.org/css-anchor-position-1/#anchor-valid
    auto isValidAnchor = [&]
    {
      // It’s being used in an inset property...
      if (!PropertyAllowsAnchorFunction(propertyID))
      {
        return false;
      }

      // ...on an absolutely-positioned element.
      if (!css::computed::IsOutOfFlow(style.Position()))
      {
        return false;
      }

      // If its <anchor-side> specifies a physical keyword, it’s being used in an inset property in that axis.
      // (For example, left can only be used in left, right, or a logical inset property in the horizontal
      // axis.)
      if (const auto *sideID = std::get_if<KeywordId>(&side);
          sideID
          && !AnchorSideMatchesInsetProperty(
            *sideID, MapInsetPropertyToPhysicalAxis(propertyID, style.GetWritingMode())))
      {
        return false;
      }

      return true;
    };

    if (!isValidAnchor())
    {
      return null;
    }

    const auto anchor = FindAnchorForAnchorFunctionAndAttemptResolution(context, krys::move(elementName));
    const auto anchorPositionedElement =
      anchor ? AnchorPositionedElementOrPseudoElement(context) : RefPtr<const web::Element> {};
    if (!anchorPositionedElement)
    {
      return null;
    }

    if (UsesBoxLayoutForAnchors(anchor->NodeDocument()))
    {
      const auto geometry = AnchoredGeometryOf(*anchorPositionedElement, *anchor);
      if (!geometry)
      {
        return null;
      }
      // It follows its default anchor in an axis if this is positioned by that, or one that scrolls with it.
      // @see https://drafts.csswg.org/css-anchor-position-1/#compensate-for-scroll
      const auto &anchoredStyle = *anchorPositionedElement->BoxStyle();
      const auto *defaultAnchor = DefaultAnchorElementFor(*anchorPositionedElement, anchoredStyle);
      if (defaultAnchor && (defaultAnchor == anchor.get() || AreInSameScroller(*defaultAnchor, *anchor)))
      {
        auto axes = style.AnchorFunctionScrollCompensatedAxes();
        axes.Add(MapInsetPropertyToPhysicalAxis(propertyID, style.GetWritingMode()));
        style.SetAnchorFunctionScrollCompensatedAxes(axes);
      }
      return InsetToAnchorSide(propertyID, *geometry, anchoredStyle.GetWritingMode(), side,
                               context.GetPositionTryFallback())
               .ToDouble()
             / style.UsedZoom();
    }

    auto *anchorRenderer = DynamicDowncast<RenderBoxModelObject>(anchor->Renderer());
    if (!anchorRenderer)
    {
      return null;
    }

    const auto *anchorPositionedRenderer = DynamicDowncast<RenderBox>(anchorPositionedElement->Renderer());
    if (!anchorPositionedRenderer)
    {
      return null;
    }

    AddAnchorFunctionScrollCompensatedAxis(
      style, *anchorPositionedRenderer, *anchorRenderer,
      MapInsetPropertyToPhysicalAxis(propertyID, style.GetWritingMode()));

    // Proceed with computing the inset value for the specified inset property.
    double insetValue = ComputeInsetValue(propertyID, *anchorRenderer, *anchorPositionedRenderer, side,
                                          context.GetPositionTryFallback())
                          .ToDouble();

    // Adjust for CSS `zoom` property and page zoom.
    return insetValue / style.UsedZoom();
  }

  // The <anchor-size> that anchor-size() uses when it doesn't give one: the axis of the property it's in.
  static specified::AnchorSize DefaultAnchorSizeForProperty(PropertyId propertyId) noexcept
  {
    switch (propertyId)
    {
      case PropertyId::Width:
      case PropertyId::MinWidth:
      case PropertyId::MaxWidth:
      case PropertyId::Left:
      case PropertyId::Right:
      case PropertyId::MarginLeft:
      case PropertyId::MarginRight:       return keywords::Width {};

      case PropertyId::Height:
      case PropertyId::MinHeight:
      case PropertyId::MaxHeight:
      case PropertyId::Top:
      case PropertyId::Bottom:
      case PropertyId::MarginTop:
      case PropertyId::MarginBottom:      return keywords::Height {};

      case PropertyId::BlockSize:
      case PropertyId::MinBlockSize:
      case PropertyId::MaxBlockSize:
      case PropertyId::InsetBlockStart:
      case PropertyId::InsetBlockEnd:
      case PropertyId::MarginBlockStart:
      case PropertyId::MarginBlockEnd:    return keywords::Block {};

      case PropertyId::InlineSize:
      case PropertyId::MinInlineSize:
      case PropertyId::MaxInlineSize:
      case PropertyId::InsetInlineStart:
      case PropertyId::InsetInlineEnd:
      case PropertyId::MarginInlineStart:
      case PropertyId::MarginInlineEnd:   return keywords::Inline {};

      default:
        krys_debug_assert_msg(false,
                              "anchor-size() being used in disallowed CSS property, which should not happen");
        return keywords::Width {};
    }
  }

  // The physical axis of @p size: logical sizes map through the containing block's writing mode, and the
  // self- ones through the box's own.
  static BoxAxis PhysicalAxisOfAnchorSize(const specified::AnchorSize &size, WritingMode writingMode,
                                          WritingMode containingWritingMode) noexcept
  {
    return krys::SwitchOn(
      size, [](keywords::Width) { return BoxAxis::Horizontal; },
      [](keywords::Height) { return BoxAxis::Vertical; },
      [&](keywords::Block) { return MapAxisLogicalToPhysical(containingWritingMode, LogicalBoxAxis::Block); },
      [&](keywords::Inline)
      { return MapAxisLogicalToPhysical(containingWritingMode, LogicalBoxAxis::Inline); },
      [&](keywords::SelfBlock) { return MapAxisLogicalToPhysical(writingMode, LogicalBoxAxis::Block); },
      [&](keywords::SelfInline) { return MapAxisLogicalToPhysical(writingMode, LogicalBoxAxis::Inline); });
  }

  Maybe<double> EvaluateAnchorSizeFunction(ComputationContext &context,
                                           Maybe<computed::ScopedName> elementName,
                                           Maybe<specified::AnchorSize> dimension) noexcept
  {
    auto propertyID = context.CssPropertyId();
    const auto &style = context.Style();

    auto isValidAnchorSize = [&]
    {
      // It’s being used in a sizing property, an inset property, or a margin property...
      if (!PropertyAllowsAnchorSizeFunction(propertyID))
      {
        return false;
      }

      // ...on an absolutely-positioned element.
      if (!css::computed::IsOutOfFlow(style.Position()))
      {
        return false;
      }

      return true;
    };

    if (!isValidAnchorSize())
    {
      return null;
    }

    const auto anchor = FindAnchorForAnchorFunctionAndAttemptResolution(context, krys::move(elementName));
    const auto anchorPositionedElement =
      anchor ? AnchorPositionedElementOrPseudoElement(context) : RefPtr<const web::Element> {};
    if (!anchorPositionedElement)
    {
      return null;
    }

    const auto resolvedDimension = dimension.value_or(DefaultAnchorSizeForProperty(propertyID));
    const auto axisIn = [&](WritingMode containingWritingMode)
    {
      const auto axis = PhysicalAxisOfAnchorSize(
        resolvedDimension, anchorPositionedElement->BoxStyle()->GetWritingMode(), containingWritingMode);
      // "For sizing properties, change the specified axis in anchor-size() functions to maintain the same
      // relative relationship to the new direction that they had to the old."
      const auto &fallback = context.GetPositionTryFallback();
      const auto isSwapped =
        fallback && css::IsSizingProperty(propertyID)
        && std::ranges::contains(fallback->Tactics, computed::PositionTryFallbackTactic::FlipStart);
      return isSwapped ? OppositeAxis(axis) : axis;
    };
    if (UsesBoxLayoutForAnchors(anchor->NodeDocument()))
    {
      const auto geometry = AnchoredGeometryOf(*anchorPositionedElement, *anchor);
      if (!geometry)
      {
        return null;
      }
      const auto size = axisIn(geometry->ContainingWritingMode) == BoxAxis::Horizontal
                          ? geometry->Anchor.Width()
                          : geometry->Anchor.Height();
      return size.ToDouble() / style.UsedZoom();
    }

    auto *anchorRenderer = DynamicDowncast<RenderBoxModelObject>(anchor->Renderer());
    if (!anchorRenderer)
    {
      return null;
    }

    const auto *anchorPositionedRenderer = anchorPositionedElement->Renderer();
    krys_debug_assert(anchorPositionedRenderer);

    const auto *anchorPositionedContainerRenderer = anchorPositionedRenderer->Container();
    krys_debug_assert(anchorPositionedContainerRenderer);

    const auto physicalDimension = axisIn(anchorPositionedContainerRenderer->Style().GetWritingMode());

    auto anchorBorderBoundingBox = anchorRenderer->BorderBoundingBox();
    if (auto *fragmentedFlow = anchorRenderer->EnclosingFragmentedFlow())
    {
      const auto *containingBlock = anchorPositionedRenderer->ContainingBlock();
      if (containingBlock && fragmentedFlow->IsDescendantOf(containingBlock))
      {
        anchorBorderBoundingBox =
          BoundingRectForFragmentedAnchor(*anchorRenderer, *containingBlock, *fragmentedFlow);
      }
    }

    // Adjust for CSS `zoom` property and page zoom.

    switch (physicalDimension)
    {
      case BoxAxis::Horizontal: return anchorBorderBoundingBox.Width().ToDouble() / style.UsedZoom();
      case BoxAxis::Vertical:   return anchorBorderBoundingBox.Height().ToDouble() / style.UsedZoom();
    }

    krys_debug_assert(false);
    return null;
  }
}
