/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2007 David Smith (catfish.man@gmail.com)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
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

#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Float.hpp"
#include "Krystal.Web/CSS/CSS2/Used/Clear.hpp"
#include "Krystal.Web/CSS/CSS2/Used/Float.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionQueries.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/TextAffinity.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/Fragmentation/RenderFragmentedFlow.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/LayoutScope.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderFlexibleBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderLayoutState.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Selection/LogicalSelectionOffsetCachesInlines.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTable.hpp"

namespace krys::web
{
  RenderBlock::RenderBlock(Type type, Element &element, css::ComputedStyle &&style,
                           EnumSet<TypeFlag> baseTypeFlags, TypeSpecificFlags typeSpecificFlags) noexcept
      : RenderBox(type, element, krys::move(style), baseTypeFlags | TypeFlag::IsRenderBlock,
                  typeSpecificFlags)
  {
    krys_debug_assert(IsRenderBlock());
  }

  RenderBlock::RenderBlock(Type type, Document &document, css::ComputedStyle &&style,
                           EnumSet<TypeFlag> baseTypeFlags, TypeSpecificFlags typeSpecificFlags) noexcept
      : RenderBox(type, document, krys::move(style), baseTypeFlags | TypeFlag::IsRenderBlock,
                  typeSpecificFlags)
  {
    krys_debug_assert(IsRenderBlock());
  }

  // Do not add any code in below destructor. Add it to willBeDestroyed() instead.
  RenderBlock::~RenderBlock() noexcept = default;

  utf8_stringview RenderBlock::RenderName() const noexcept
  {
    if (IsBody())
    {
      return u8"RenderBody"; // FIXME: Temporary hack until we know that the regression tests pass.
    }
    if (IsFieldset())
    {
      return u8"RenderFieldSet"; // FIXME: Remove eventually, but done to keep tests from breaking.
    }
    if (IsFloating())
    {
      return u8"RenderBlock (floating)";
    }
    if (IsOutOfFlowPositioned())
    {
      return u8"RenderBlock (positioned)";
    }
    if (IsAnonymousBlock())
    {
      return u8"RenderBlock (anonymous)";
    }
    // FIXME: Temporary hack while the new generated content system is being implemented.
    if (IsPseudoElement())
    {
      return u8"RenderBlock (generated)";
    }
    if (IsAnonymous())
    {
      return u8"RenderBlock (generated)";
    }
    if (IsRelativelyPositioned())
    {
      return u8"RenderBlock (relative positioned)";
    }
    if (IsStickilyPositioned())
    {
      return u8"RenderBlock (sticky positioned)";
    }
    return u8"RenderBlock";
  }

  namespace
  {
    // The weak maps upstream are keyed by address here: entries are removed when either renderer is
    // destroyed.
    using TrackedDescendantsMap = HashMap<const RenderBlock *, UniquePtr<TrackedRendererListHashSet>>;
    using TrackedContainerMap = HashMap<const RenderBox *, HashSet<const RenderBlock *>>;

    TrackedDescendantsMap *s_percentHeightDescendantsMap = nullptr;
    TrackedContainerMap *s_percentHeightContainerMap = nullptr;

    void InsertIntoTrackedRendererMaps(const RenderBlock &container, RenderBox &descendant) noexcept
    {
      if (!s_percentHeightDescendantsMap)
      {
        s_percentHeightDescendantsMap = new TrackedDescendantsMap;
        s_percentHeightContainerMap = new TrackedContainerMap;
      }

      auto &descendantSet = (*s_percentHeightDescendantsMap)[&container];
      if (!descendantSet)
      {
        descendantSet = CreateUnique<TrackedRendererListHashSet>();
      }

      bool added = descendantSet->insert(&descendant).second;
      if (!added)
      {
        krys_debug_assert(s_percentHeightContainerMap->contains(&descendant));
        krys_debug_assert(s_percentHeightContainerMap->at(&descendant).contains(&container));
        return;
      }

      auto &containerSet = (*s_percentHeightContainerMap)[&descendant];
      krys_debug_assert(!containerSet.contains(&container));
      containerSet.insert(&container);
    }

    void RemoveFromTrackedRendererMaps(RenderBox &descendant) noexcept
    {
      if (!s_percentHeightDescendantsMap)
      {
        return;
      }

      auto containerSetIterator = s_percentHeightContainerMap->find(&descendant);
      if (containerSetIterator == s_percentHeightContainerMap->end())
      {
        return;
      }
      auto containerSet = krys::move(containerSetIterator->second);
      s_percentHeightContainerMap->erase(containerSetIterator);
      for (const auto *container : containerSet)
      {
        // FIXME: Disabling this assert temporarily until we fix the layout
        // bugs associated with positioned objects not properly cleared from
        // their ancestor chain before being moved. See webkit bug 93766.
        // krys_debug_assert(descendant.IsDescendantOf(container));
        auto descendantsMapIterator = s_percentHeightDescendantsMap->find(container);
        krys_debug_assert(descendantsMapIterator != s_percentHeightDescendantsMap->end());
        if (descendantsMapIterator == s_percentHeightDescendantsMap->end())
        {
          continue;
        }
        auto &descendantSet = descendantsMapIterator->second;
        krys_debug_assert(descendantSet->contains(&descendant));
        descendantSet->erase(&descendant);
        if (descendantSet->empty())
        {
          s_percentHeightDescendantsMap->erase(descendantsMapIterator);
        }
      }
    }

    void RemoveContainerFromTrackedRendererMaps(const RenderBlock &container) noexcept
    {
      if (!s_percentHeightDescendantsMap)
      {
        return;
      }

      auto descendantsMapIterator = s_percentHeightDescendantsMap->find(&container);
      if (descendantsMapIterator == s_percentHeightDescendantsMap->end())
      {
        return;
      }
      for (auto *descendant : *descendantsMapIterator->second)
      {
        auto containerSetIterator = s_percentHeightContainerMap->find(descendant);
        if (containerSetIterator == s_percentHeightContainerMap->end())
        {
          continue;
        }
        containerSetIterator->second.erase(&container);
        if (containerSetIterator->second.empty())
        {
          s_percentHeightContainerMap->erase(containerSetIterator);
        }
      }
      s_percentHeightDescendantsMap->erase(descendantsMapIterator);
    }
  }

  namespace
  {
    // The weak maps upstream are keyed by address here: a containing block's entries are removed when it's
    // destroyed, and a box's when it's destroyed or leaves its containing block.
    class OutOfFlowDescendantsMap
    {
    private:
      using DescendantsMap = HashMap<const RenderBlock *, UniquePtr<TrackedRendererListHashSet>>;
      using ContainerMap = HashMap<const RenderBox *, const RenderBlock *>;

      DescendantsMap _descendantsMap;
      ContainerMap _containerMap;

    public:
      void AddDescendant(const RenderBlock &containingBlock, RenderBox &outOfFlowDescendant) noexcept
      {
        // Protect against double insert where a descendant would end up with multiple containing blocks.
        if (auto previous = _containerMap.find(&outOfFlowDescendant);
            previous != _containerMap.end() && previous->second != &containingBlock)
        {
          if (auto *descendants = PositionedRenderers(*previous->second))
          {
            descendants->erase(&outOfFlowDescendant);
          }
        }

        auto &descendants = _descendantsMap[&containingBlock];
        if (!descendants)
        {
          descendants = CreateUnique<TrackedRendererListHashSet>();
        }

        auto isNewEntry = false;
        if (!Is<RenderView>(containingBlock) || descendants->empty())
        {
          isNewEntry = descendants->insert(&outOfFlowDescendant).second;
        }
        else if (outOfFlowDescendant.IsFixedPositioned()
                 || dom::IsInTopLayerOrBackdrop(outOfFlowDescendant.Style(),
                                                outOfFlowDescendant.GetElement()))
        {
          isNewEntry = descendants->AppendOrMoveToLast(&outOfFlowDescendant).second;
        }
        else
        {
          auto ensureLayoutDepentBoxPosition = [&]
          {
            // RenderView is a special containing block as it may hold both absolute and fixed positioned
            // containing blocks. When a fixed positioned box is also a descendant of an absolute positioned
            // box anchored to the RenderView, we have to make sure that the absolute positioned box is
            // inserted before the fixed box to follow block layout dependency.
            for (auto it = descendants->begin(); it != descendants->end(); ++it)
            {
              if ((*it)->IsFixedPositioned())
              {
                isNewEntry = descendants->InsertBefore(it, &outOfFlowDescendant).second;
                return;
              }
            }
            isNewEntry = descendants->AppendOrMoveToLast(&outOfFlowDescendant).second;
          };
          ensureLayoutDepentBoxPosition();
        }

        if (!isNewEntry)
        {
          krys_debug_assert(_containerMap.contains(&outOfFlowDescendant));
          return;
        }
        _containerMap[&outOfFlowDescendant] = &containingBlock;
      }

      void RemoveDescendant(const RenderBox &outOfFlowDescendant) noexcept
      {
        auto containerIterator = _containerMap.find(&outOfFlowDescendant);
        if (containerIterator == _containerMap.end())
        {
          return;
        }
        const auto *containingBlock = containerIterator->second;
        _containerMap.erase(containerIterator);

        auto descendantsIterator = _descendantsMap.find(containingBlock);
        krys_debug_assert(descendantsIterator != _descendantsMap.end());
        if (descendantsIterator == _descendantsMap.end())
        {
          return;
        }

        auto &descendants = descendantsIterator->second;
        auto *descendant = const_cast<RenderBox *>(&outOfFlowDescendant);
        krys_debug_assert(descendants->contains(descendant));

        descendants->erase(descendant);
        if (descendants->empty())
        {
          _descendantsMap.erase(descendantsIterator);
        }
      }

      void RemoveContainingBlock(const RenderBlock &containingBlock) noexcept
      {
        auto descendantsIterator = _descendantsMap.find(&containingBlock);
        if (descendantsIterator == _descendantsMap.end())
        {
          return;
        }
        auto descendants = krys::move(descendantsIterator->second);
        _descendantsMap.erase(descendantsIterator);

        for (auto *renderer : *descendants)
        {
          _containerMap.erase(renderer);
        }
      }

      KRYS_NODISCARD TrackedRendererListHashSet *
        PositionedRenderers(const RenderBlock &containingBlock) const noexcept
      {
        auto it = _descendantsMap.find(&containingBlock);
        return it != _descendantsMap.end() ? it->second.get() : nullptr;
      }
    };

    KRYS_NODISCARD OutOfFlowDescendantsMap &GetOutOfFlowDescendantsMap() noexcept
    {
      static OutOfFlowDescendantsMap mapForOutOfFlowDescendants;
      return mapForOutOfFlowDescendants;
    }
  }

  void RenderBlock::WillBeDestroyed() noexcept
  {
    RemoveFromUpdateScrollInfoAfterLayoutTransaction();
    RemoveContainerFromTrackedRendererMaps(*this);
    GetOutOfFlowDescendantsMap().RemoveContainingBlock(*this);
    (void)View().FrameView().LayoutContext().TakeBoxesNeedingTransformUpdateAfterContainerLayout(*this);
    RenderBox::WillBeDestroyed();
  }

  TrackedRendererListHashSet *RenderBlock::OutOfFlowBoxes() const noexcept
  {
    return GetOutOfFlowDescendantsMap().PositionedRenderers(*this);
  }

  void RenderBlock::AddOutOfFlowBox(RenderBox &outOfFlowBox) noexcept
  {
    krys_debug_assert(outOfFlowBox.IsOutOfFlowPositioned());
    krys_debug_assert(!IsAnonymousBlock());

    outOfFlowBox.ClearGridAreaContentSize();

    if (outOfFlowBox.IsRenderFragmentedFlow())
    {
      return;
    }
    // FIXME: Find out if we can do this as part of outOfFlowBox.setChildNeedsLayout(MarkOnlyThis)
    if (outOfFlowBox.NeedsLayout())
    {
      // We should turn this bit on only while in layout.
      krys_debug_assert(OutOfFlowChildNeedsLayout() || View().FrameView().LayoutContext().IsInLayout());
      SetOutOfFlowChildNeedsLayoutBit(true);
    }
    GetOutOfFlowDescendantsMap().AddDescendant(*this, outOfFlowBox);
  }

  void RenderBlock::RemoveOutOfFlowBox(const RenderBox &rendererToRemove) noexcept
  {
    GetOutOfFlowDescendantsMap().RemoveDescendant(rendererToRemove);
  }

  namespace
  {
    void MarkRendererAndParentForLayout(RenderBox &renderer) noexcept
    {
      renderer.SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      if (renderer.ShouldInvalidatePreferredWidths())
      {
        renderer.SetNeedsPreferredWidthsUpdate(RenderObjectMarkingBehavior::MarkOnlyThis);
      }
      auto *parentBlock =
        RenderObject::ContainingBlockForPositionType(css::computed::PositionType::Static, renderer);
      if (!parentBlock)
      {
        krys_debug_assert(false);
        return;
      }
      // Parent has to be mark for layout to run static positioning on the out-of-flow content.
      parentBlock->SetChildNeedsLayout();
    }
  }

  void RenderBlock::RemoveOutOfFlowBoxes(const RenderBlock *newContainingBlockCandidate,
                                         ContainingBlockState containingBlockState) noexcept
  {
    auto *outOfFlowDescendants = OutOfFlowBoxes();
    if (!outOfFlowDescendants)
    {
      return;
    }

    List<RenderBox *> renderersToRemove;
    if (!newContainingBlockCandidate)
    {
      // We don't form containing block for these boxes anymore (either through style change or internal
      // render tree shuffle)
      for (auto *renderer : *outOfFlowDescendants)
      {
        renderersToRemove.push_back(renderer);

        MarkRendererAndParentForLayout(*renderer);
        auto markNewContainingBlockForLayout = [&]
        {
          auto isAbsolutePositioned = renderer->IsAbsolutelyPositioned();
          // During style change we can't tell which ancestor is going to be the final containing block, so
          // let's just mark the new candidate dirty.
          auto *newContainingBlock = ContainingBlock();
          for (; newContainingBlock
                 && (isAbsolutePositioned ? !newContainingBlock->CanContainAbsolutelyPositionedObjects()
                                          : newContainingBlock->CanContainFixedPositionObjects());
               newContainingBlock = newContainingBlock->ContainingBlock())
          {
          }
          if (newContainingBlock)
          {
            newContainingBlock->SetNeedsLayout();
          }
        };
        markNewContainingBlockForLayout();
      }
    }
    else if (containingBlockState == ContainingBlockState::NewContainingBlock)
    {
      // Some of the positioned boxes are getting transferred over to newContainingBlockCandidate.
      for (auto *renderer : *outOfFlowDescendants)
      {
        if (!renderer->IsDescendantOf(newContainingBlockCandidate))
        {
          continue;
        }
        renderersToRemove.push_back(renderer);
        MarkRendererAndParentForLayout(*renderer);
      }
    }
    else
    {
      krys_debug_assert(false);
    }

    for (auto *renderer : renderersToRemove)
    {
      RemoveOutOfFlowBox(*renderer);
    }
  }

  bool RenderBlock::IsContainingBlockAncestorFor(RenderObject &renderer) const noexcept
  {
    for (const auto *ancestor = renderer.ContainingBlock(); ancestor; ancestor = ancestor->ContainingBlock())
    {
      if (ancestor == this)
      {
        return true;
      }
    }
    return false;
  }

  void RenderBlock::AddPercentHeightDescendant(RenderBox &descendant) noexcept
  {
    InsertIntoTrackedRendererMaps(*this, descendant);
  }

  void RenderBlock::RemovePercentHeightDescendant(RenderBox &descendant) noexcept
  {
    // We query the map directly, rather than looking at style's
    // logicalHeight()/logicalMinHeight()/logicalMaxHeight() since those
    // can change with writing mode/directional changes.
    RemoveFromTrackedRendererMaps(descendant);
  }

  TrackedRendererListHashSet *RenderBlock::PercentHeightDescendants() const noexcept
  {
    if (!s_percentHeightDescendantsMap)
    {
      return nullptr;
    }
    auto it = s_percentHeightDescendantsMap->find(this);
    return it != s_percentHeightDescendantsMap->end() ? it->second.get() : nullptr;
  }

  bool RenderBlock::HasPercentHeightContainerMap() noexcept
  {
    return s_percentHeightContainerMap;
  }

  void RenderBlock::ClearPercentHeightDescendantsFrom(RenderBox &parent) noexcept
  {
    if (!s_percentHeightContainerMap)
    {
      return;
    }

    for (RenderObject *child = parent.FirstChild(); child; child = child->NextInPreOrder(&parent))
    {
      if (auto *box = DynamicDowncast<RenderBox>(*child))
      {
        RemoveFromTrackedRendererMaps(*box);
      }
    }
  }

  LayoutUnit RenderBlock::LogicalLeftOffsetForContent() const noexcept
  {
    LayoutUnit logicalLeftOffset =
      Style().GetWritingMode().IsHorizontal() ? BorderLeft() + PaddingLeft() : BorderTop() + PaddingTop();
    if (IsHorizontalWritingMode() && css::computed::ShouldPlaceVerticalScrollbarOnLeft(Style()))
    {
      logicalLeftOffset += LayoutUnit(VerticalScrollbarWidth());
    }
    return logicalLeftOffset;
  }

  LayoutUnit RenderBlock::LogicalRightOffsetForContent() const noexcept
  {
    LayoutUnit logicalRightOffset =
      Style().GetWritingMode().IsHorizontal() ? BorderLeft() + PaddingLeft() : BorderTop() + PaddingTop();
    if (IsHorizontalWritingMode() && css::computed::ShouldPlaceVerticalScrollbarOnLeft(Style()))
    {
      logicalRightOffset += LayoutUnit(VerticalScrollbarWidth());
    }
    logicalRightOffset += ContentBoxLogicalWidth();
    return logicalRightOffset;
  }

  LayoutUnit RenderBlock::EndOffsetForContent() const noexcept
  {
    return !Style().GetWritingMode().IsLogicalLeftInlineStart()
             ? LogicalLeftOffsetForContent()
             : LogicalWidth() - LogicalRightOffsetForContent();
  }

  LayoutUnit RenderBlock::StartOffsetForContent() const noexcept
  {
    return Style().GetWritingMode().IsLogicalLeftInlineStart()
             ? LogicalLeftOffsetForContent()
             : LogicalWidth() - LogicalRightOffsetForContent();
  }

  LayoutUnit RenderBlock::LogicalRightOffsetForLine(LayoutUnit position,
                                                    LayoutUnit logicalHeight) const noexcept
  {
    return LogicalRightFloatOffsetForLine(position, LogicalRightOffsetForContent(), logicalHeight);
  }

  LayoutUnit RenderBlock::LogicalLeftOffsetForLine(LayoutUnit position,
                                                   LayoutUnit logicalHeight) const noexcept
  {
    return LogicalLeftFloatOffsetForLine(position, LogicalLeftOffsetForContent(), logicalHeight);
  }

  LayoutUnit RenderBlock::EndOffsetForLine(LayoutUnit position, LayoutUnit logicalHeight) const noexcept
  {
    return !Style().GetWritingMode().IsLogicalLeftInlineStart()
             ? LogicalLeftOffsetForLine(position, logicalHeight)
             : LogicalWidth() - LogicalRightOffsetForLine(position, logicalHeight);
  }

  LayoutUnit RenderBlock::StartOffsetForLine(LayoutUnit position, LayoutUnit logicalHeight) const noexcept
  {
    return Style().GetWritingMode().IsLogicalLeftInlineStart()
             ? LogicalLeftOffsetForLine(position, logicalHeight)
             : LogicalWidth() - LogicalRightOffsetForLine(position, logicalHeight);
  }

  LayoutUnit RenderBlock::AvailableLogicalWidthForLine(LayoutUnit position,
                                                       LayoutUnit logicalHeight) const noexcept
  {
    auto logicalRightOffsetForLine = LogicalRightOffsetForLine(position, logicalHeight);
    auto logicalLeftOffsetForLine = LogicalLeftOffsetForLine(position, logicalHeight);
    return std::max(0_lu, logicalRightOffsetForLine - logicalLeftOffsetForLine);
  }

  bool RenderBlock::HasDefiniteLogicalHeight() const noexcept
  {
    return static_cast<bool>(AvailableLogicalHeightForPercentageComputation());
  }

  Maybe<LayoutUnit> RenderBlock::AvailableLogicalHeightForPercentageComputation() const noexcept
  {
    // For anonymous blocks that are skipped during percentage height calculation,
    // we consider them to have an indefinite height.
    if (SkipContainingBlockForPercentHeightCalculation(*this, false))
    {
      return null;
    }

    auto availableHeight = [&]() -> Maybe<LayoutUnit>
    {
      if (auto overridingLogicalHeightForFlex =
            (IsFlexItem() ? Downcast<RenderFlexibleBox>(Parent())
                              ->UsedFlexItemOverridingLogicalHeightForPercentageResolution(*this)
                          : null))
      {
        return ContentBoxLogicalHeight(*overridingLogicalHeightForFlex);
      }

      if (auto overridingLogicalHeightForGrid = (IsGridItem() ? OverridingBorderBoxLogicalHeight() : null))
      {
        return ContentBoxLogicalHeight(*overridingLogicalHeightForGrid);
      }

      const auto &style = Style();
      if (auto fixedLogicalHeight = style.LogicalHeight().TryFixed())
      {
        auto contentBoxHeight = AdjustContentBoxLogicalHeightForBoxSizing(
          LayoutUnit {fixedLogicalHeight->ResolveZoom(style.UsedZoomForLength())});
        return std::max(0_lu, ConstrainContentBoxLogicalHeightByMinMax(
                                contentBoxHeight - LayoutUnit(ScrollbarLogicalHeight()), null));
      }

      if (ShouldComputeLogicalHeightFromAspectRatio())
      {
        // Only grid is expected to be in a state where it is calculating pref width and having unknown
        // logical width.
        if (IsRenderGrid() && NeedsPreferredLogicalWidthsUpdate() && !style.LogicalWidth().IsSpecified())
        {
          return null;
        }
        return BlockSizeFromAspectRatio(HorizontalBorderAndPaddingExtent(), VerticalBorderAndPaddingExtent(),
                                        static_cast<double>(LayoutUnit {style.LogicalAspectRatio()}),
                                        style.BoxSizingForAspectRatio(), LogicalWidth(), style.AspectRatio(),
                                        IsRenderReplaced());
      }

      // A positioned element that specified both top/bottom or that specifies
      // height should be treated as though it has a height explicitly specified
      // that can be used for any percentage computations.
      auto isOutOfFlowPositionedWithSpecifiedHeight =
        IsOutOfFlowPositioned()
        && (!style.LogicalHeight().IsAuto()
            || (!style.InsetBefore().IsAuto() && !style.InsetAfter().IsAuto()));
      if (isOutOfFlowPositionedWithSpecifiedHeight)
      {
        // Don't allow this to affect the block' size() member variable, since this
        // can get called while the block is still laying out its kids.
        return std::max(0_lu, ComputeLogicalHeight(LogicalHeight(), 0_lu).Extent
                                - BorderAndPaddingLogicalHeight() - LayoutUnit(ScrollbarLogicalHeight()));
      }

      if (style.LogicalHeight().IsPercentOrCalculated())
      {
        if (auto heightWithScrollbar = ComputePercentageLogicalHeight(style.LogicalHeight()))
        {
          auto contentBoxHeightWithScrollbar =
            AdjustContentBoxLogicalHeightForBoxSizing(*heightWithScrollbar);
          // We need to adjust for min/max height because this method does not handle the min/max of the
          // current block, its caller does. So the return value from the recursive call will not have been
          // adjusted yet.
          return std::max(0_lu,
                          ConstrainContentBoxLogicalHeightByMinMax(
                            contentBoxHeightWithScrollbar - LayoutUnit(ScrollbarLogicalHeight()), null));
        }
        return null;
      }

      if (IsRenderView())
      {
        return View().PageOrViewLogicalHeight();
      }

      return null;
    };
    return availableHeight();
  }

  namespace
  {
    KRYS_NODISCARD bool IsRenderBlockFlowOrRenderButton(RenderElement &renderElement) noexcept
    {
      // We include isRenderButton in this check because buttons are implemented
      // using flex box but should still support first-line|first-letter.
      // The flex box and specs require that flex box and grid do not support
      // first-line|first-letter, though.
      // FIXME: Remove when buttons are implemented with align-items instead of
      // flex box.
      return renderElement.IsRenderBlockFlow() || renderElement.IsRenderButton();
    }

    KRYS_NODISCARD RenderBlock *FindFirstLetterBlock(RenderBlock *start) noexcept
    {
      RenderBlock *firstLetterBlock = start;
      while (true)
      {
        bool canHaveFirstLetterRenderer =
          firstLetterBlock->Style().HasPseudoStyle(css::PseudoElementType::FirstLetter)
          && firstLetterBlock->CanHaveGeneratedChildren()
          && IsRenderBlockFlowOrRenderButton(*firstLetterBlock);
        if (canHaveFirstLetterRenderer)
        {
          return firstLetterBlock;
        }

        RenderElement *parentBlock = firstLetterBlock->Parent();
        if (firstLetterBlock->IsBlockLevelReplacedOrAtomicInline() || !parentBlock
            || parentBlock->FirstChild() != firstLetterBlock
            || !IsRenderBlockFlowOrRenderButton(*parentBlock))
        {
          return nullptr;
        }
        firstLetterBlock = Downcast<RenderBlock>(parentBlock);
      }

      return nullptr;
    }
  }

  Pair<RenderObject *, RenderElement *>
    RenderBlock::FirstLetterAndContainer(RenderObject *skipThisAsFirstLetter) noexcept
  {
    // Don't recur
    if (Style().GetPseudoElementType() == css::PseudoElementType::FirstLetter)
    {
      return {};
    }

    // FIXME: We need to destroy the first-letter object if it is no longer the first child. Need to find
    // an efficient way to check for that situation though before implementing anything.
    RenderElement *firstLetterContainer = FindFirstLetterBlock(this);
    if (!firstLetterContainer)
    {
      return {};
    }

    // Drill into inlines looking for our first text descendant.
    auto *firstLetter = firstLetterContainer->FirstChild();
    while (firstLetter)
    {
      if (Is<RenderText>(*firstLetter))
      {
        if (firstLetter == skipThisAsFirstLetter)
        {
          firstLetter = firstLetter->NextSibling();
          continue;
        }
        break;
      }

      auto &current = Downcast<RenderElement>(*firstLetter);
      if (Is<RenderListMarker>(current))
      {
        firstLetter = current.NextSibling();
      }
      else if (current.IsFloatingOrOutOfFlowPositioned())
      {
        if (current.Style().GetPseudoElementType() == css::PseudoElementType::FirstLetter)
        {
          firstLetter = current.FirstChild();
          break;
        }
        firstLetter = current.NextSibling();
      }
      else if (current.IsBlockLevelReplacedOrAtomicInline() || current.IsRenderButton()
               || current.IsRenderMenuList())
      {
        break;
      }
      else if (current.IsRenderFlexibleBox() || current.IsRenderGrid())
      {
        return {};
      }
      else if (current.Style().HasPseudoStyle(css::PseudoElementType::FirstLetter)
               && current.CanHaveGeneratedChildren())
      {
        // We found a lower-level node with first-letter, which supersedes the higher-level style
        firstLetterContainer = &current;
        firstLetter = current.FirstChild();
      }
      else
      {
        firstLetter = current.FirstChild();
      }
    }

    if (!firstLetter)
    {
      return {};
    }

    return {firstLetter, firstLetterContainer};
  }

  bool RenderBlock::EstablishesIndependentFormattingContextIgnoringDisplayType(
    const css::ComputedStyle &style) const noexcept
  {
    if (!GetElement())
    {
      krys_debug_assert(IsAnonymous());
      return false;
    }

    auto isBlockBoxWithPotentiallyScrollableOverflow = [&]
    {
      return css::computed::IsBlockType(style.Display())
             && css::computed::GeneratesBlockContainer(style.Display()) && HasNonVisibleOverflow()
             && style.OverflowX() != css::computed::Overflow::Clip
             && style.OverflowX() != css::computed::Overflow::Visible;
    };

    return style.UsedFloat() != css::computed::Float::None || css::computed::IsOutOfFlow(style.Position())
           || isBlockBoxWithPotentiallyScrollableOverflow()
           || css::used::Contain(style).Contains(css::computed::ContainValue::Layout)
           || style.ContainerType() != css::computed::ContainerType::Normal
           || css::used::ShouldApplyPaintContainment(style, *GetElement())
           || (css::computed::IsBlockType(style.Display()) && !style.BlockStepSize().IsNone());
  }

  bool RenderBlock::EstablishesIndependentFormattingContext() const noexcept
  {
    const auto &style = Style();
    if (EstablishesIndependentFormattingContextIgnoringDisplayType(style))
    {
      return true;
    }

    if (IsGridItem())
    {
      // Grid items establish a new independent formatting context, unless they're a subgrid
      // https://drafts.csswg.org/css-grid-2/#grid-item-display
      if (!style.GridTemplateColumns().Subgrid && !style.GridTemplateRows().Subgrid)
      {
        return true;
      }
      // Masonry makes grid items not subgrids.
      if (auto *parentGridBox = DynamicDowncast<RenderGrid>(Parent()))
      {
        return parentGridBox->IsMasonry();
      }
    }

    return false;
  }

  TextRun RenderBlock::ConstructTextRun(utf8_stringview stringView, const css::ComputedStyle &style,
                                        ExpansionBehavior expansion, EnumSet<TextRunFlag> flags) noexcept
  {
    auto textDirection = text::TextDirection::LTR;
    bool directionalOverride = false;
    if (flags.contains(TextRunFlag::RespectDirection))
    {
      textDirection = style.GetWritingMode().BidiDirection();
    }
    if (flags.contains(TextRunFlag::RespectDirectionOverride))
    {
      directionalOverride = IsOverride(style.UnicodeBidi());
    }

    // The security disc characters (-webkit-text-security) were dropped, so the text is used as it is.
    return TextRun {.Text = stringView,
                    .Direction = textDirection,
                    .DirectionalOverride = directionalOverride,
                    .ExpansionBehavior = expansion};
  }

  TextRun RenderBlock::ConstructTextRun(const RenderText &text, const css::ComputedStyle &style,
                                        ExpansionBehavior expansion) noexcept
  {
    return ConstructTextRun(utf8_stringview {text.Text()}, style, expansion);
  }

  TextRun RenderBlock::ConstructTextRun(const RenderText &text, size_t offset, size_t length,
                                        const css::ComputedStyle &style, ExpansionBehavior expansion) noexcept
  {
    krys_debug_assert(offset + length <= text.Text().size());
    return ConstructTextRun(utf8_stringview {text.Text()}.substr(offset, length), style, expansion);
  }

  bool RenderBlock::CreatesNewFormattingContext() const noexcept
  {
    // Writing-mode changes establish an independent block formatting context
    // if the box is a block-container.
    // https://drafts.csswg.org/css-writing-modes/#block-flow
    if (IsWritingModeRoot() && IsBlockContainer())
    {
      return true;
    }
    const auto &style = Style();
    if (IsBlockContainer() && !style.AlignContent().IsNormal())
    {
      return true;
    }
    return IsNonReplacedAtomicInlineLevelBox() || css::computed::IsFlexOrGridContainer(style.Display())
           || IsInFlowFlexChild() || IsRenderTable() || IsRenderTableCell() || IsRenderTableCaption()
           || IsFieldset() || IsExcludedAndPlacedInBorder() || IsDocumentElementRenderer()
           || IsRenderFragmentedFlow() || IsLegacyRenderSVGForeignObject()
           || css::computed::SpecifiesColumns(style) || style.ColumnSpan() == css::computed::ColumnSpan::All
           || style.Display() == css::computed::Display::FlowRoot
           || EstablishesIndependentFormattingContext();
  }

  void RenderBlock::StyleWillChange(css::StyleDifference diff, const css::ComputedStyle &newStyle) noexcept
  {
    const css::ComputedStyle *oldStyle = HasInitializedStyle() ? &Style() : nullptr;
    SetBlockLevelReplacedOrAtomicInline(css::computed::IsInlineType(newStyle.Display()));
    if (oldStyle)
    {
      RemoveOutOfFlowBoxesIfNeededOnStyleChange(*this, *oldStyle, newStyle);
      if (IsLegend() && oldStyle->UsedFloat() == css::computed::Float::None
          && newStyle.UsedFloat() != css::computed::Float::None)
      {
        SetIsExcludedFromNormalLayout(false);
      }
    }
    RenderBox::StyleWillChange(diff, newStyle);
  }

  bool RenderBlock::ScrollbarWidthDidChange(const css::ComputedStyle &oldStyle,
                                            const css::ComputedStyle &newStyle,
                                            ScrollbarOrientation orientation) const noexcept
  {
    return (orientation == ScrollbarOrientation::Vertical ? IncludeVerticalScrollbarSize()
                                                          : IncludeHorizontalScrollbarSize())
           && oldStyle.ScrollbarWidth() != newStyle.ScrollbarWidth();
  }

  bool RenderBlock::PaddingBoxLogicaHeightChanged(const css::ComputedStyle &oldStyle,
                                                  const css::ComputedStyle &newStyle) const noexcept
  {
    auto scrollbarHeightDidChange = [&](auto orientation)
    {
      return (orientation == ScrollbarOrientation::Vertical ? IncludeVerticalScrollbarSize()
                                                            : IncludeHorizontalScrollbarSize())
             && oldStyle.ScrollbarWidth() != newStyle.ScrollbarWidth();
    };
    if (newStyle.GetWritingMode().IsHorizontal())
    {
      return oldStyle.BorderTopWidth() != newStyle.BorderTopWidth()
             || oldStyle.BorderBottomWidth() != newStyle.BorderBottomWidth()
             || scrollbarHeightDidChange(ScrollbarOrientation::Horizontal);
    }
    return oldStyle.BorderLeftWidth() != newStyle.BorderLeftWidth()
           || oldStyle.BorderRightWidth() != newStyle.BorderRightWidth()
           || scrollbarHeightDidChange(ScrollbarOrientation::Vertical);
  }

  bool RenderBlock::ContentBoxLogicalWidthChanged(const css::ComputedStyle &oldStyle,
                                                  const css::ComputedStyle &newStyle) const noexcept
  {
    if (newStyle.GetWritingMode().IsHorizontal())
    {
      return oldStyle.BorderLeftWidth() != newStyle.BorderLeftWidth()
             || oldStyle.BorderRightWidth() != newStyle.BorderRightWidth()
             || oldStyle.PaddingLeft() != newStyle.PaddingLeft()
             || oldStyle.PaddingRight() != newStyle.PaddingRight()
             || ScrollbarWidthDidChange(oldStyle, newStyle, ScrollbarOrientation::Vertical);
    }

    return oldStyle.BorderTopWidth() != newStyle.BorderTopWidth()
           || oldStyle.BorderBottomWidth() != newStyle.BorderBottomWidth()
           || oldStyle.PaddingTop() != newStyle.PaddingTop()
           || oldStyle.PaddingBottom() != newStyle.PaddingBottom()
           || ScrollbarWidthDidChange(oldStyle, newStyle, ScrollbarOrientation::Horizontal);
  }

  void RenderBlock::StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept
  {
    RenderBox::StyleDidChange(diff, oldStyle);

    if (oldStyle)
    {
      AdjustFragmentedFlowStateOnContainingBlockChangeIfNeeded(*oldStyle, Style());
    }

    PropagateStyleToAnonymousChildren(StylePropagationType::BlockAndRubyChildren);

    // It's possible for our border/padding to change, but for the overall logical width of the block to
    // end up being the same. We keep track of this change so in layoutBlock, we can know to set
    // relayoutChildren=true.
    auto shouldForceRelayoutChildren = false;
    if (oldStyle && diff == css::StyleDifferenceResult::Layout && NeedsLayout())
    {
      // Out-of-flow boxes anchored to the padding box.
      shouldForceRelayoutChildren =
        ContentBoxLogicalWidthChanged(*oldStyle, Style())
        || (OutOfFlowBoxes() && PaddingBoxLogicaHeightChanged(*oldStyle, Style()));
    }
    SetShouldForceRelayoutChildren(shouldForceRelayoutChildren);
  }

  bool RenderBlock::ChildrenPreventSelfCollapsing() const noexcept
  {
    // Whether or not we collapse is dependent on whether all our normal flow children
    // are also self-collapsing.
    for (RenderBox *child = FirstChildBox(); child; child = child->NextSiblingBox())
    {
      if (child->IsFloatingOrOutOfFlowPositioned())
      {
        continue;
      }
      if (!child->IsSelfCollapsingBlock())
      {
        return true;
      }
    }
    return false;
  }

  bool RenderBlock::IsSelfCollapsingBlock() const noexcept
  {
    // We are not self-collapsing if we
    // (a) have a non-zero height according to layout (an optimization to avoid wasting time)
    // (b) are a table,
    // (c) have border/padding,
    // (d) have a min-height
    // (e) have specified that one of our margins can't collapse using a CSS extension

    if (IsOutOfFlowPositioned())
    {
      return false;
    }

    auto minHeightIsPositive = [&]
    {
      const auto &logicalMinHeight = Style().LogicalMinHeight();
      if (auto fixedValue = logicalMinHeight.TryFixed())
      {
        return fixedValue->IsPositive();
      }
      if (auto percentageValue = logicalMinHeight.TryPercentage())
      {
        return percentageValue->IsPositive();
      }
      return logicalMinHeight.IsCalculated();
    };

    auto heightIsZeroOrAuto = [&]
    {
      auto handleNonZeroPercentageOrCalc = [&]
      {
        // While in quirks mode there's always a fixed height ancestor to resolve percent value against (ICB),
        // in standards mode we can only use the containing block.
        if (GetDocument().InQuirksMode())
        {
          return false;
        }
        auto *containingBlock = this->ContainingBlock();
        if (!containingBlock)
        {
          krys_debug_assert(false);
          return false;
        }
        return Is<RenderView>(*containingBlock) || !containingBlock->Style().LogicalHeight().IsFixed();
      };

      const auto &logicalHeight = Style().LogicalHeight();
      if (auto fixedValue = logicalHeight.TryFixed())
      {
        return fixedValue->IsZero();
      }
      if (auto percentageValue = logicalHeight.TryPercentage())
      {
        if (percentageValue->IsZero())
        {
          return true;
        }
        return handleNonZeroPercentageOrCalc();
      }
      if (logicalHeight.IsCalculated())
      {
        return handleNonZeroPercentageOrCalc();
      }
      return logicalHeight.IsAuto();
    };

    if (LogicalHeight() > 0 || IsRenderTable() || BorderAndPaddingLogicalHeight() || minHeightIsPositive())
    {
      return false;
    }

    if (heightIsZeroOrAuto())
    {
      // If the height is 0 or auto, then whether or not we are a self-collapsing block depends
      // on whether we have content that is all self-collapsing or not.
      return !CreatesNewFormattingContext() && !ChildrenPreventSelfCollapsing();
    }

    return false;
  }

  namespace
  {
    KRYS_NODISCARD inline bool IsDelayingUpdateScrollInfoAfterLayout(const RenderBlock &renderer) noexcept
    {
      auto *transaction =
        renderer.View().FrameView().LayoutContext().UpdateScrollInfoAfterLayoutTransactionIfExists();
      // FIXME: https://bugs.webkit.org/show_bug.cgi?id=97937
      // Workaround for now. We cannot delay the scroll info for overflow
      // for items with opposite writing directions, as the contents needs
      // to overflow in that direction
      return transaction && transaction->NestedCount && !renderer.GetWritingMode().IsBlockFlipped();
    }
  }

  void RenderBlock::Layout() noexcept
  {
    // Table cells call layoutBlock directly, so don't add any logic here. Put code into layoutBlock().
    {
      auto scope = LayoutScope {*this};
      LayoutBlock(RelayoutChildren::No);
    }

    // It's safe to check for control clip here, since controls can never be table cells.
    // If we have a lightweight clip, there can never be any overflow from children.
    if (HasControlClip() && _overflow && !IsDelayingUpdateScrollInfoAfterLayout(*this))
    {
      ClearLayoutOverflow();
    }

    InvalidateBackgroundObscurationStatus();
  }

  bool RenderBlock::RecomputeLogicalWidth() noexcept
  {
    LayoutUnit oldWidth = LogicalWidth();

    UpdateLogicalWidth();

    bool hasBorderOrPaddingLogicalWidthChanged = this->HasBorderOrPaddingLogicalWidthChanged();
    SetShouldForceRelayoutChildren(false);

    return oldWidth != LogicalWidth() || hasBorderOrPaddingLogicalWidthChanged;
  }

  void RenderBlock::LayoutBlock(RelayoutChildren, LayoutUnit) noexcept
  {
    krys_debug_assert(false);
  }

  // Overflow is always relative to the border-box of the element in question.
  // Therefore, if the element has a vertical scrollbar placed on the left, an overflow rect at x=2px would
  // conceptually intersect the scrollbar.
  void RenderBlock::ComputeOverflow(LayoutUnit oldClientAfterEdge,
                                    EnumSet<ComputeOverflowOptions> options) noexcept
  {
    ClearOverflow();
    AddOverflowFromInFlowChildren(options);
    AddOverflowFromOutOfFlowBoxes();

    if (HasNonVisibleOverflow())
    {
      auto includePaddingAfter = [&]
      {
        // When we have overflow clip, propagate the original spillout since it will include collapsed bottom
        // margins and bottom padding.
        auto clientRect = FlippedClientBoxRect();
        auto rectToApply = clientRect;
        // Set the axis we don't care about to be 1, since we want this overflow to always be considered
        // reachable.
        if (IsHorizontalWritingMode())
        {
          rectToApply.SetWidth(1_lu);
          rectToApply.SetHeight(std::max(0_lu, oldClientAfterEdge - clientRect.Y()));
        }
        else
        {
          rectToApply.SetWidth(std::max(0_lu, oldClientAfterEdge - clientRect.X()));
          rectToApply.SetHeight(1_lu);
        }
        AddLayoutOverflow(rectToApply);
      };
      includePaddingAfter();
      if (HasRenderOverflow())
      {
        _overflow->SetLayoutClientAfterEdge(oldClientAfterEdge);
      }
    }

    // Add visual overflow from box-shadow, border-image-outset and outline.
    AddVisualEffectOverflow();

    // Add visual overflow from theme.
    AddVisualOverflowFromTheme();
  }

  void RenderBlock::ClearLayoutOverflow() noexcept
  {
    if (!_overflow)
    {
      return;
    }

    if (VisualOverflowRect() == BorderBoxRect())
    {
      // FIXME: Implement complete solution for fragments overflow.
      ClearOverflow();
      return;
    }

    _overflow->SetLayoutOverflow(BorderBoxRect());
  }

  void RenderBlock::AddOverflowFromOutOfFlowBoxes() noexcept
  {
    TrackedRendererListHashSet *outOfFlowDescendants = OutOfFlowBoxes();
    if (!outOfFlowDescendants)
    {
      return;
    }

    for (auto *outOfFlowBox : *outOfFlowDescendants)
    {
      // Fixed positioned elements don't contribute to layout overflow, since they don't scroll with the
      // content.
      if (outOfFlowBox->IsAbsolutelyPositioned())
      {
        AddOverflowFromContainedBox(*outOfFlowBox);
      }
    }
  }

  void RenderBlock::AddVisualOverflowFromTheme() noexcept
  {
    if (!css::computed::IsNativeAppearance(Style().UsedAppearance()))
    {
      return;
    }

    RectF inflatedRect = BorderBoxRect();
    RenderTheme::Singleton().AdjustRepaintRect(*this, inflatedRect);
    AddVisualOverflow(LayoutRect(SnappedRectI(LayoutRect(inflatedRect))));

    if (auto *fragmentedFlow = EnclosingFragmentedFlow())
    {
      fragmentedFlow->AddFragmentsVisualOverflowFromTheme(*this);
    }
  }

  void RenderBlock::SetLogicalLeftForChild(RenderBox &child, LayoutUnit logicalLeft,
                                           ApplyLayoutDeltaMode applyDelta) noexcept
  {
    if (IsHorizontalWritingMode())
    {
      if (applyDelta == ApplyLayoutDelta)
      {
        View().FrameView().LayoutContext().AddLayoutDelta(LayoutSize(child.X() - logicalLeft, 0_lu));
      }
      child.SetX(logicalLeft);
    }
    else
    {
      if (applyDelta == ApplyLayoutDelta)
      {
        View().FrameView().LayoutContext().AddLayoutDelta(LayoutSize(0_lu, child.Y() - logicalLeft));
      }
      child.SetY(logicalLeft);
    }
  }

  void RenderBlock::SetLogicalTopForChild(RenderBox &child, LayoutUnit logicalTop,
                                          ApplyLayoutDeltaMode applyDelta) noexcept
  {
    if (IsHorizontalWritingMode())
    {
      if (applyDelta == ApplyLayoutDelta)
      {
        View().FrameView().LayoutContext().AddLayoutDelta(LayoutSize(0_lu, child.Y() - logicalTop));
      }
      child.SetY(logicalTop);
    }
    else
    {
      if (applyDelta == ApplyLayoutDelta)
      {
        View().FrameView().LayoutContext().AddLayoutDelta(LayoutSize(child.X() - logicalTop, 0_lu));
      }
      child.SetX(logicalTop);
    }
  }

  void RenderBlock::UpdateBlockChildDirtyBitsBeforeLayout(RelayoutChildren relayoutChildren,
                                                          RenderBox &child) noexcept
  {
    if (child.IsOutOfFlowPositioned())
    {
      return;
    }

    // FIXME: Technically percentage height objects only need a relayout if their percentage isn't going to be
    // turned into an auto value. Add a method to determine this, so that we can avoid the relayout.
    auto childHasRelativeHeight = [&]
    {
      const auto &style = child.Style();
      return style.Height().IsPercentOrCalculated() || style.MinHeight().IsPercentOrCalculated()
             || style.MaxHeight().IsPercentOrCalculated();
    };
    if (relayoutChildren == RelayoutChildren::Yes || (childHasRelativeHeight() && !IsRenderView()))
    {
      child.SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
    }

    // If relayoutChildren is set and the child has percentage padding or an embedded content box, we also
    // need to invalidate the childs pref widths.
    if (relayoutChildren == RelayoutChildren::Yes && child.ShouldInvalidatePreferredWidths())
    {
      child.SetNeedsPreferredWidthsUpdate(MarkingBehavior::MarkOnlyThis);
    }
  }

  void RenderBlock::SimplifiedNormalFlowLayout() noexcept
  {
    krys_debug_assert(!ChildrenInline());

    for (auto &box : ChildrenOfType<RenderBox>(*this))
    {
      if (!box.IsOutOfFlowPositioned())
      {
        box.LayoutIfNeeded();
      }
    }
  }

  bool RenderBlock::CanPerformSimplifiedLayout() const noexcept
  {
    if (SelfNeedsLayout() || NormalChildNeedsLayout() || OutOfFlowChildNeedsStaticPositionLayout())
    {
      return false;
    }
    if (auto wasSkippedDuringLastLayout = WasSkippedDuringLastLayoutDueToContentVisibility();
        wasSkippedDuringLastLayout && *wasSkippedDuringLastLayout)
    {
      return false;
    }
    if (LayoutContext().IsSkippedContentRootForLayout(*this)
        && (OutOfFlowChildNeedsLayout() || CanContainFixedPositionObjects()))
    {
      return false;
    }
    if (IsSkippedContentRoot(*this) && FirstChild()
        && FirstChild()->WasSkippedDuringLastLayoutDueToContentVisibility())
    {
      return false;
    }
    return OutOfFlowChildNeedsLayout() || NeedsSimplifiedNormalFlowLayout();
  }

  bool RenderBlock::SimplifiedLayout() noexcept
  {
    if (!CanPerformSimplifiedLayout())
    {
      return false;
    }

    LayoutStateMaintainer statePusher(*this, LocationOffset(),
                                      IsTransformed() || Style().GetWritingMode().IsBlockFlipped());
    if (NeedsOutOfFlowMovementLayout() && !TryLayoutDoingOutOfFlowMovementOnly())
    {
      return false;
    }

    // Lay out positioned descendants or objects that just need to recompute overflow.
    if (NeedsSimplifiedNormalFlowLayout())
    {
      SimplifiedNormalFlowLayout();
    }

    // Make sure a forced break is applied after the content if we are a flow thread in a simplified layout.
    // This ensures the size information is correctly computed for the last auto-height fragment receiving
    // content.
    if (auto *fragmentedFlow = DynamicDowncast<RenderFragmentedFlow>(*this))
    {
      fragmentedFlow->ApplyBreakAfterContent(ClientLogicalBottom());
    }

    // Lay out our positioned objects if our positioned child bit is set.
    // Also, if an absolute position element inside a relative positioned container moves, and the absolute
    // element has a fixed position child, neither the fixed element nor its container learn of the movement
    // since outOfFlowChildNeedsLayout() is only marked as far as the relative positioned container. So if we
    // can have fixed pos objects in our positioned objects list check if any of them are statically
    // positioned and thus need to move with their absolute ancestors.
    bool canContainFixedPosObjects = CanContainFixedPositionObjects();
    if (OutOfFlowChildNeedsLayout() || canContainFixedPosObjects)
    {
      LayoutOutOfFlowBoxes(RelayoutChildren::No, !OutOfFlowChildNeedsLayout() && canContainFixedPosObjects);
    }

    // Recompute our overflow information.
    // FIXME: We could do better here by computing a temporary overflow object from layoutOutOfFlowBoxes and
    // only updating our overflow if we either used to have overflow or if the new temporary object has
    // overflow. For now just always recompute overflow.  This is no worse performance-wise than the old code
    // that called rightmostPosition and lowestPosition on every relayout so it's not a regression.
    // computeOverflow expects the bottom edge before we clamp our height. Since this information isn't
    // available during simplifiedLayout, we cache the value in m_overflow.
    LayoutUnit oldClientAfterEdge =
      HasRenderOverflow() ? _overflow->LayoutClientAfterEdge() : ClientLogicalBottom();
    ComputeOverflow(oldClientAfterEdge, {ComputeOverflowOptions::RecomputeFloats});

    UpdateLayerTransform();

    UpdateScrollInfoAfterLayout();

    ClearNeedsLayout();
    return true;
  }

  void RenderBlock::MarkFixedPositionBoxForLayoutIfNeeded(RenderBox &positionedChild) noexcept
  {
    if (positionedChild.Style().Position() != css::computed::PositionType::Fixed)
    {
      return;
    }

    bool hasStaticBlockPosition =
      css::computed::HasStaticBlockPosition(positionedChild.Style(), IsHorizontalWritingMode());
    bool hasStaticInlinePosition =
      css::computed::HasStaticInlinePosition(positionedChild.Style(), IsHorizontalWritingMode());
    if (!hasStaticBlockPosition && !hasStaticInlinePosition)
    {
      return;
    }

    auto *parent = positionedChild.Parent();
    while (parent && !Is<RenderView>(*parent)
           && parent->Style().Position() != css::computed::PositionType::Absolute)
    {
      parent = parent->Parent();
    }
    if (!parent || parent->Style().Position() != css::computed::PositionType::Absolute)
    {
      return;
    }

    if (hasStaticInlinePosition)
    {
      LogicalExtentComputedValues computedValues;
      positionedChild.ComputeLogicalWidth(computedValues);
      LayoutUnit newLeft = computedValues.Position;
      if (newLeft != positionedChild.LogicalLeft())
      {
        positionedChild.SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
      }
    }
    else if (hasStaticBlockPosition)
    {
      auto logicalTop = positionedChild.LogicalTop();
      if (logicalTop
          != positionedChild.ComputeLogicalHeight(positionedChild.LogicalHeight(), logicalTop).Position)
      {
        positionedChild.SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
      }
    }
  }

  void RenderBlock::LayoutOutOfFlowBox(RenderBox &outOfFlowBox, RelayoutChildren relayoutChildren,
                                       bool fixedPositionObjectsOnly) noexcept
  {
    krys_debug_assert(outOfFlowBox.IsOutOfFlowPositioned());

    if (LayoutContext().IsSkippedContentRootForLayout(*this))
    {
      outOfFlowBox.ClearNeedsLayoutForSkippedContent();
      return;
    }

    EstimateFragmentRangeForBoxChild(outOfFlowBox);

    // A fixed position element with an absolute positioned ancestor has no way of knowing if the latter has
    // changed position. So if this is a fixed position element, mark it for layout if it has an abspos
    // ancestor and needs to move with that ancestor, i.e. it has static position.
    MarkFixedPositionBoxForLayoutIfNeeded(outOfFlowBox);
    if (fixedPositionObjectsOnly)
    {
      outOfFlowBox.LayoutIfNeeded();
      return;
    }

    // When a non-positioned block element moves, it may have positioned children that are implicitly
    // positioned relative to the non-positioned block.  Rather than trying to detect all of these movement
    // cases, we just always lay out positioned objects that are positioned implicitly like this.  Such
    // objects are rare, and so in typical DHTML menu usage (where everything is positioned explicitly) this
    // should not incur a performance penalty.
    // Those in an inline box go by where its lines ended up, which can have changed without them.
    if (relayoutChildren == RelayoutChildren::Yes
        || (css::computed::HasStaticBlockPosition(outOfFlowBox.Style(), IsHorizontalWritingMode())
            && outOfFlowBox.Parent() != this)
        || Is<RenderInline>(outOfFlowBox.Container()))
    {
      outOfFlowBox.SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
    }

    // If relayoutChildren is set and the child has percentage padding or an embedded content box, we also
    // need to invalidate the childs pref widths.
    if (relayoutChildren == RelayoutChildren::Yes && outOfFlowBox.ShouldInvalidatePreferredWidths())
    {
      outOfFlowBox.SetNeedsPreferredWidthsUpdate(MarkingBehavior::MarkOnlyThis);
    }

    outOfFlowBox.MarkForPaginationRelayoutIfNeeded();

    // We don't have to do a full layout.  We just have to update our position. Try that first. If we have
    // shrink-to-fit width and we hit the available width constraint, the layoutIfNeeded() will catch it and
    // do a full layout.
    if (outOfFlowBox.NeedsOutOfFlowMovementLayoutOnly() && outOfFlowBox.TryLayoutDoingOutOfFlowMovementOnly())
    {
      if (css::IsAnchorPositioned(outOfFlowBox.Style()))
      {
        css::CaptureScrollSnapshots(outOfFlowBox);
      }
      outOfFlowBox.ClearNeedsLayout();
    }

    // If we are paginated or in a line grid, compute a vertical position for our object now.
    // If it's wrong we'll lay out again.
    LayoutUnit oldLogicalTop;
    auto *layoutState = View().FrameView().LayoutContext().LayoutState();
    bool needsBlockDirectionLocationSetBeforeLayout =
      outOfFlowBox.NeedsLayout() && layoutState && layoutState->NeedsBlockDirectionLocationSetBeforeLayout();
    if (needsBlockDirectionLocationSetBeforeLayout)
    {
      if (IsHorizontalWritingMode() == outOfFlowBox.IsHorizontalWritingMode())
      {
        outOfFlowBox.UpdateLogicalHeight();
      }
      else
      {
        outOfFlowBox.UpdateLogicalWidth();
      }
      oldLogicalTop = LogicalTopForChild(outOfFlowBox);
    }

    outOfFlowBox.LayoutIfNeeded();

    auto *parent = outOfFlowBox.Parent();
    bool layoutChanged = false;
    if (auto *flexibleBox = DynamicDowncast<RenderFlexibleBox>(*parent);
        flexibleBox && flexibleBox->SetStaticPositionForPositionedLayout(outOfFlowBox))
    {
      // The static position of an abspos child of a flexbox depends on its size
      // (for example, they can be centered). So we may have to reposition the
      // item after layout.
      // FIXME: We could probably avoid a layout here and just reposition?
      layoutChanged = true;
    }

    // Lay out again if our estimate was wrong.
    if (layoutChanged
        || (needsBlockDirectionLocationSetBeforeLayout && LogicalTopForChild(outOfFlowBox) != oldLogicalTop))
    {
      outOfFlowBox.SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
      outOfFlowBox.LayoutIfNeeded();
    }

    if (UpdateFragmentRangeForBoxChild(outOfFlowBox))
    {
      outOfFlowBox.SetNeedsLayout(MarkingBehavior::MarkOnlyThis);
      outOfFlowBox.LayoutIfNeeded();
    }

    if (layoutState && layoutState->IsPaginated())
    {
      if (auto *blockFlow = DynamicDowncast<RenderBlockFlow>(*this))
      {
        blockFlow->AdjustSizeContainmentChildForPagination(outOfFlowBox, outOfFlowBox.LogicalTop());
      }
    }
  }

  void RenderBlock::LayoutOutOfFlowBoxes(RelayoutChildren relayoutChildren,
                                         bool fixedPositionObjectsOnly) noexcept
  {
    auto *outOfFlowDescendants = OutOfFlowBoxes();
    if (!outOfFlowDescendants)
    {
      return;
    }

    // Do not cache outOfFlowDescendants->end() in a local variable, since |outOfFlowDescendants| can be
    // mutated as it is walked. We always need to fetch the new end() value dynamically.
    for (auto it = outOfFlowDescendants->begin(); it != outOfFlowDescendants->end(); ++it)
    {
      LayoutOutOfFlowBox(**it, relayoutChildren, fixedPositionObjectsOnly);
    }
  }

  void RenderBlock::MarkOutOfFlowBoxesForLayout() noexcept
  {
    auto *outOfFlowDescendants = OutOfFlowBoxes();
    if (!outOfFlowDescendants)
    {
      return;
    }

    for (auto *descendant : *outOfFlowDescendants)
    {
      descendant->SetChildNeedsLayout();
    }
  }

  bool RenderBlock::HasLineIfEmpty() const noexcept
  {
    auto *element = GetElement();
    return element && element->IsRootEditableElement();
  }

  Maybe<LayoutUnit> RenderBlock::FirstLineBaseline() const noexcept
  {
    if (ShouldApplyLayoutContainment())
    {
      return null;
    }

    if (IsWritingModeRoot() && !IsFlexItem())
    {
      return null;
    }

    auto firstInFlowBaseline = [&]() -> Maybe<LayoutUnit>
    {
      for (auto *child = FirstInFlowChildBox(); child; child = child->NextInFlowSiblingBox())
      {
        if (child->IsExcludedAndPlacedInBorder())
        {
          continue;
        }
        if (auto baseline = child->FirstLineBaseline())
        {
          return LayoutUnit(child->LogicalTop().ToInt()) + *baseline;
        }
      }
      return null;
    };
    return firstInFlowBaseline();
  }

  Maybe<LayoutUnit> RenderBlock::LastLineBaseline() const noexcept
  {
    if (ShouldApplyLayoutContainment())
    {
      return null;
    }

    if (IsWritingModeRoot() && !IsFlexItem())
    {
      return null;
    }

    auto lastInFlowBaseline = [&]() -> Maybe<LayoutUnit>
    {
      for (auto *child = LastInFlowChildBox(); child; child = child->PreviousInFlowSiblingBox())
      {
        if (child->IsExcludedAndPlacedInBorder())
        {
          continue;
        }
        if (auto baseline = child->LastLineBaseline())
        {
          return LayoutUnit(child->LogicalTop().ToInt()) + *baseline;
        }
      }
      return null;
    };
    return lastInFlowBaseline();
  }

  void RenderBlock::SetTrimmedMarginForChild(RenderBox &child, css::computed::MarginTrimSide side) noexcept
  {
    switch (side)
    {
      case css::computed::MarginTrimSide::BlockStart:  SetMarginBeforeForChild(child, 0_lu); break;
      case css::computed::MarginTrimSide::BlockEnd:    SetMarginAfterForChild(child, 0_lu); break;
      case css::computed::MarginTrimSide::InlineStart: SetMarginStartForChild(child, 0_lu); break;
      case css::computed::MarginTrimSide::InlineEnd:   SetMarginEndForChild(child, 0_lu); break;
    }

    child.MarkMarginAsTrimmed(side);
  }

  LayoutUnit RenderBlock::CollapsedMarginBeforeForChild(const RenderBox &child) const noexcept
  {
    // If the child has the same directionality as we do, then we can just return its
    // collapsed margin.
    if (!child.IsWritingModeRoot())
    {
      return child.CollapsedMarginBefore();
    }

    // The child has a different directionality.  If the child is parallel, then it's just
    // flipped relative to us.  We can use the collapsed margin for the opposite edge.
    if (child.IsHorizontalWritingMode() == IsHorizontalWritingMode())
    {
      return child.CollapsedMarginAfter();
    }

    // The child is perpendicular to us, which means its margins don't collapse but are on the
    // "logical left/right" sides of the child box.  We can just return the raw margin in this case.
    return MarginBeforeForChild(child);
  }

  LayoutUnit RenderBlock::CollapsedMarginAfterForChild(const RenderBox &child) const noexcept
  {
    // If the child has the same directionality as we do, then we can just return its
    // collapsed margin.
    if (!child.IsWritingModeRoot())
    {
      return child.CollapsedMarginAfter();
    }

    // The child has a different directionality.  If the child is parallel, then it's just
    // flipped relative to us.  We can use the collapsed margin for the opposite edge.
    if (child.IsHorizontalWritingMode() == IsHorizontalWritingMode())
    {
      return child.CollapsedMarginBefore();
    }

    // The child is perpendicular to us, which means its margins don't collapse but are on the
    // "logical left/right" side of the child box.  We can just return the raw margin in this case.
    return MarginAfterForChild(child);
  }

  bool RenderBlock::HasMarginBeforeQuirk(const RenderBox &child) const noexcept
  {
    // If the child has the same directionality as we do, then we can just return its
    // margin quirk.
    if (!child.IsWritingModeRoot())
    {
      auto *childBlock = DynamicDowncast<RenderBlock>(child);
      return childBlock ? childBlock->HasMarginBeforeQuirk() : child.Style().MarginBefore().HasQuirk();
    }

    // The child has a different directionality. If the child is parallel, then it's just
    // flipped relative to us. We can use the opposite edge.
    if (child.IsHorizontalWritingMode() == IsHorizontalWritingMode())
    {
      auto *childBlock = DynamicDowncast<RenderBlock>(child);
      return childBlock ? childBlock->HasMarginAfterQuirk() : child.Style().MarginAfter().HasQuirk();
    }

    // The child is perpendicular to us and box sides are never quirky in html.css, and we don't really care
    // about whether or not authors specified quirky ems, since they're an implementation detail.
    return false;
  }

  bool RenderBlock::HasMarginAfterQuirk(const RenderBox &child) const noexcept
  {
    // If the child has the same directionality as we do, then we can just return its
    // margin quirk.
    if (!child.IsWritingModeRoot())
    {
      auto *childBlock = DynamicDowncast<RenderBlock>(child);
      return childBlock ? childBlock->HasMarginAfterQuirk() : child.Style().MarginAfter().HasQuirk();
    }

    // The child has a different directionality. If the child is parallel, then it's just
    // flipped relative to us. We can use the opposite edge.
    if (child.IsHorizontalWritingMode() == IsHorizontalWritingMode())
    {
      auto *childBlock = DynamicDowncast<RenderBlock>(child);
      return childBlock ? childBlock->HasMarginBeforeQuirk() : child.Style().MarginBefore().HasQuirk();
    }

    // The child is perpendicular to us and box sides are never quirky in html.css, and we don't really care
    // about whether or not authors specified quirky ems, since they're an implementation detail.
    return false;
  }

  void RenderBlock::UpdateDescendantTransformsAfterLayout() noexcept
  {
    auto boxes =
      View().FrameView().LayoutContext().TakeBoxesNeedingTransformUpdateAfterContainerLayout(*this);
    for (auto &box : boxes)
    {
      if (box && box->HasLayer())
      {
        box->Layer()->UpdateTransform();
      }
    }
  }

  void RenderBlock::LayoutExcludedChildren(RelayoutChildren relayoutChildren) noexcept
  {
    if (!IsFieldset())
    {
      return;
    }

    bool hadIntrinsicBorder = _intrinsicBorderForFieldset != 0;
    _intrinsicBorderForFieldset = 0;

    // Any other legend is laid out like any other child, whatever it was before.
    auto *box = FindFieldsetLegend();
    for (auto &child : ChildrenOfType<RenderBox>(*this))
    {
      if (&child != box && child.IsLegend())
      {
        child.SetIsExcludedFromNormalLayout(false);
      }
    }

    if (!box)
    {
      // Layout started the contents after a border that's now thinner.
      if (hadIntrinsicBorder)
      {
        SetLogicalHeight(BorderAndPaddingBefore());
      }
      return;
    }

    box->SetIsExcludedFromNormalLayout(true);

    auto &legend = *box;
    if (relayoutChildren == RelayoutChildren::Yes)
    {
      legend.SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
    }
    legend.LayoutIfNeeded();

    // Across the box, as a block would be (its margins, auto ones among them, having been computed), and as
    // its `text-align` says, which is what `align` maps to.
    LayoutUnit logicalLeft;
    auto textAlign = legend.Style().TextAlign();
    if (GetWritingMode().IsBidiLTR())
    {
      switch (textAlign)
      {
        case css::computed::TextAlign::Center:
          logicalLeft = (LogicalWidth() - LogicalWidthForChild(legend)) / 2;
          break;
        case css::computed::TextAlign::Right:
          logicalLeft = LogicalWidth() - BorderAndPaddingEnd() - LogicalWidthForChild(legend);
          break;
        default: logicalLeft = BorderAndPaddingStart() + MarginStartForChild(legend); break;
      }
    }
    else
    {
      switch (textAlign)
      {
        case css::computed::TextAlign::Left: logicalLeft = BorderAndPaddingEnd(); break;
        case css::computed::TextAlign::Center:
        {
          // The extra pixel goes to the end side in right to left too.
          LayoutUnit centeredWidth = LogicalWidth() - LogicalWidthForChild(legend);
          logicalLeft = centeredWidth - centeredWidth / 2;
          break;
        }
        default:
          logicalLeft = LogicalWidth() - BorderAndPaddingStart() - MarginStartForChild(legend)
                        - LogicalWidthForChild(legend);
          break;
      }
    }
    // Lines start from the bottom in left to right sideways-lr, and from the top in right to left.
    if (GetWritingMode().IsBidiLTR() != GetWritingMode().IsLogicalLeftInlineStart())
    {
      logicalLeft = LogicalWidth() - LogicalWidthForChild(legend) - logicalLeft;
    }
    SetLogicalLeftForChild(legend, logicalLeft);

    // Centred on the border, or at its start if it's taller; what's taller adds to the border. The margin
    // before is ignored, as in other browsers.
    LayoutUnit fieldsetBorderBefore = BorderBefore();
    LayoutUnit legendLogicalHeight = LogicalHeightForChild(legend);
    LayoutUnit topPositionForLegend = std::max(0_lu, (fieldsetBorderBefore - legendLogicalHeight) / 2);
    LayoutUnit bottomPositionForLegend =
      topPositionForLegend + legendLogicalHeight + MarginAfterForChild(legend);
    SetLogicalTopForChild(legend, topPositionForLegend);
    if (bottomPositionForLegend > fieldsetBorderBefore)
    {
      _intrinsicBorderForFieldset = bottomPositionForLegend - fieldsetBorderBefore;
    }

    // The border now includes the legend, so the contents start after it and the padding.
    SetLogicalHeight(BorderAndPaddingBefore());
  }

  RenderBox *RenderBlock::FindFieldsetLegend(FieldsetFindLegendOption option) const noexcept
  {
    if (IsSkippedContentRoot(*this))
    {
      return nullptr;
    }
    for (auto &legend : ChildrenOfType<RenderBox>(*this))
    {
      if (option == FieldsetFindLegendOption::IgnoreFloatingOrOutOfFlow
          && legend.IsFloatingOrOutOfFlowPositioned())
      {
        continue;
      }
      if (legend.IsLegend())
      {
        return const_cast<RenderBox *>(&legend);
      }
    }
    return nullptr;
  }

  void RenderBlock::AdjustBorderBoxRectForPainting(LayoutRect &paintRect) noexcept
  {
    if (!IsFieldset() || !_intrinsicBorderForFieldset)
    {
      return;
    }
    auto *legend = FindFieldsetLegend();
    if (!legend)
    {
      return;
    }

    // The border is painted through the middle of the legend.
    if (GetWritingMode().IsHorizontal())
    {
      LayoutUnit yOff = std::max(0_lu, (legend->Height() - RenderBox::BorderBefore()) / 2);
      paintRect.SetHeight(paintRect.Height() - yOff);
      if (GetWritingMode().IsBlockTopToBottom())
      {
        paintRect.SetY(paintRect.Y() + yOff);
      }
    }
    else
    {
      LayoutUnit xOff = std::max(0_lu, (legend->Width() - RenderBox::BorderBefore()) / 2);
      paintRect.SetWidth(paintRect.Width() - xOff);
      if (GetWritingMode().IsBlockLeftToRight())
      {
        paintRect.SetX(paintRect.X() + xOff);
      }
    }
  }

  LayoutRect RenderBlock::PaintRectToClipOutFromBorder(const LayoutRect &paintRect) noexcept
  {
    LayoutRect clipRect;
    if (!IsFieldset())
    {
      return clipRect;
    }
    auto *legend = FindFieldsetLegend();
    if (!legend)
    {
      return clipRect;
    }

    LayoutUnit borderExtent = RenderBox::BorderBefore();
    if (GetWritingMode().IsHorizontal())
    {
      clipRect.SetX(paintRect.X() + legend->X());
      clipRect.SetY(GetWritingMode().IsBlockTopToBottom()
                      ? paintRect.Y()
                      : paintRect.Y() + paintRect.Height() - borderExtent);
      clipRect.SetWidth(legend->Width());
      clipRect.SetHeight(borderExtent);
    }
    else
    {
      clipRect.SetX(GetWritingMode().IsBlockLeftToRight() ? paintRect.X()
                                                          : paintRect.X() + paintRect.Width() - borderExtent);
      clipRect.SetY(paintRect.Y() + legend->Y());
      clipRect.SetWidth(borderExtent);
      clipRect.SetHeight(legend->Height());
    }
    return clipRect;
  }

  RectEdges<LayoutUnit> RenderBlock::BorderWidths() const noexcept
  {
    return {BorderTop(), BorderRight(), BorderBottom(), BorderLeft()};
  }

  LayoutUnit RenderBlock::BorderTop() const noexcept
  {
    if (!GetWritingMode().IsBlockTopToBottom() || !_intrinsicBorderForFieldset)
    {
      return RenderBox::BorderTop();
    }
    return RenderBox::BorderTop() + _intrinsicBorderForFieldset;
  }

  LayoutUnit RenderBlock::BorderLeft() const noexcept
  {
    if (!GetWritingMode().IsBlockLeftToRight() || !_intrinsicBorderForFieldset)
    {
      return RenderBox::BorderLeft();
    }
    return RenderBox::BorderLeft() + _intrinsicBorderForFieldset;
  }

  LayoutUnit RenderBlock::BorderBottom() const noexcept
  {
    if (GetWritingMode().BlockDirection() != FlowDirection::BottomToTop || !_intrinsicBorderForFieldset)
    {
      return RenderBox::BorderBottom();
    }
    return RenderBox::BorderBottom() + _intrinsicBorderForFieldset;
  }

  LayoutUnit RenderBlock::BorderRight() const noexcept
  {
    if (GetWritingMode().BlockDirection() != FlowDirection::RightToLeft || !_intrinsicBorderForFieldset)
    {
      return RenderBox::BorderRight();
    }
    return RenderBox::BorderRight() + _intrinsicBorderForFieldset;
  }

  LayoutUnit RenderBlock::BorderBefore() const noexcept
  {
    return RenderBox::BorderBefore() + _intrinsicBorderForFieldset;
  }

  LayoutUnit RenderBlock::AdjustBorderBoxLogicalHeightForBoxSizing(LayoutUnit height) const noexcept
  {
    // `height` doesn't count what the legend adds to the border, as in other browsers.
    LayoutUnit bordersPlusPadding = BorderAndPaddingLogicalHeight();
    if (Style().BoxSizing() == css::computed::BoxSizing::ContentBox)
    {
      return height + bordersPlusPadding - _intrinsicBorderForFieldset;
    }
    return std::max(height, bordersPlusPadding);
  }

  LayoutUnit RenderBlock::AdjustContentBoxLogicalHeightForBoxSizing(Maybe<LayoutUnit> height) const noexcept
  {
    if (!height)
    {
      return 0;
    }
    LayoutUnit result = *height;
    if (Style().BoxSizing() == css::computed::BoxSizing::BorderBox)
    {
      result -= BorderAndPaddingLogicalHeight();
    }
    else
    {
      result -= _intrinsicBorderForFieldset;
    }
    return std::max(0_lu, result);
  }

  LayoutUnit RenderBlock::AdjustIntrinsicLogicalHeightForBoxSizing(LayoutUnit height) const noexcept
  {
    if (Style().BoxSizing() == css::computed::BoxSizing::BorderBox)
    {
      return height + BorderAndPaddingLogicalHeight();
    }
    return height + _intrinsicBorderForFieldset;
  }

  void RenderBlock::PaintExcludedChildrenInBorder(PaintInfo &paintInfo,
                                                  const LayoutPoint &paintOffset) noexcept
  {
    if (!IsFieldset())
    {
      return;
    }
    auto *box = FindFieldsetLegend();
    if (!box || !box->IsExcludedFromNormalLayout() || box->HasSelfPaintingLayer())
    {
      return;
    }
    box->PaintAsInlineBlock(paintInfo, FlipForWritingModeForChild(*box, paintOffset));
  }

  bool RenderBlock::HitTestExcludedChildrenInBorder(const HitTestRequest &request, HitTestResult &result,
                                                    const HitTestLocation &locationInContainer,
                                                    const LayoutPoint &accumulatedOffset,
                                                    HitTestAction hitTestAction) noexcept
  {
    if (!IsFieldset())
    {
      return false;
    }
    auto *legend = FindFieldsetLegend();
    if (!legend || !legend->IsExcludedFromNormalLayout() || legend->HasSelfPaintingLayer())
    {
      return false;
    }
    auto childHitTest =
      hitTestAction == HitTestChildBlockBackgrounds ? HitTestChildBlockBackground : hitTestAction;
    return legend->NodeAtPoint(request, result, locationInContainer,
                               FlipForWritingModeForChild(*legend, accumulatedOffset), childHitTest);
  }

  void RenderBlock::ComputeIntrinsicLogicalWidths(LayoutUnit &minLogicalWidth,
                                                  LayoutUnit &maxLogicalWidth) const noexcept
  {
    krys_debug_assert(!ChildrenInline());
    if (ShouldApplySizeOrInlineSizeContainment())
    {
      if (auto width = ExplicitIntrinsicInnerLogicalWidth())
      {
        minLogicalWidth = *width;
        maxLogicalWidth = *width;
      }
    }
    else if (!ShouldApplyInlineSizeContainment())
    {
      ComputeBlockPreferredLogicalWidths(minLogicalWidth, maxLogicalWidth);
    }

    maxLogicalWidth = std::max(minLogicalWidth, maxLogicalWidth);

    auto scrollbarWidth = LayoutUnit(IntrinsicScrollbarLogicalWidthIncludingGutter());
    maxLogicalWidth += scrollbarWidth;
    minLogicalWidth += scrollbarWidth;
  }

  void RenderBlock::ComputePreferredLogicalWidths() noexcept
  {
    krys_debug_assert(NeedsPreferredLogicalWidthsUpdate());

    _minPreferredLogicalWidth = 0_lu;
    _maxPreferredLogicalWidth = 0_lu;

    const auto &styleToUse = Style();
    auto logicalWidth = OverridingLogicalWidthForFlexBasisComputation().value_or(styleToUse.LogicalWidth());
    if (auto fixedLogicalWidth = logicalWidth.TryFixed();
        !IsRenderTableCell() && fixedLogicalWidth && fixedLogicalWidth->IsPositiveOrZero())
    {
      _minPreferredLogicalWidth = AdjustContentBoxLogicalWidthForBoxSizing(
        LayoutUnit {fixedLogicalWidth->ResolveZoom(styleToUse.UsedZoomForLength())});
      _maxPreferredLogicalWidth = _minPreferredLogicalWidth;
    }
    else if (logicalWidth.IsMaxContent())
    {
      ComputeIntrinsicLogicalWidths(_minPreferredLogicalWidth, _maxPreferredLogicalWidth);
      _minPreferredLogicalWidth = _maxPreferredLogicalWidth;
    }
    else if (ShouldComputeLogicalWidthFromAspectRatio())
    {
      _minPreferredLogicalWidth = _maxPreferredLogicalWidth =
        (ComputeLogicalWidthFromAspectRatio() - BorderAndPaddingLogicalWidth());
      _minPreferredLogicalWidth = std::max(0_lu, _minPreferredLogicalWidth);
      _maxPreferredLogicalWidth = std::max(0_lu, _maxPreferredLogicalWidth);
    }
    else
    {
      ComputeIntrinsicLogicalWidths(_minPreferredLogicalWidth, _maxPreferredLogicalWidth);
    }

    RenderBox::ComputePreferredLogicalWidths(styleToUse.LogicalMinWidth(), styleToUse.LogicalMaxWidth(),
                                             BorderAndPaddingLogicalWidth());

    ClearNeedsPreferredWidthsUpdate();
  }

  void RenderBlock::ComputeBlockPreferredLogicalWidths(LayoutUnit &minLogicalWidth,
                                                       LayoutUnit &maxLogicalWidth) const noexcept
  {
    krys_debug_assert(!ShouldApplyInlineSizeContainment());
    auto *containingBlock = this->ContainingBlock();
    if (!containingBlock)
    {
      krys_debug_assert(false);
      return;
    }

    LayoutUnit childMinWidth;
    LayoutUnit childMaxWidth;
    if (ComputePreferredWidthsForExcludedChildren(childMinWidth, childMaxWidth))
    {
      minLogicalWidth = std::max(childMinWidth, minLogicalWidth);
      maxLogicalWidth = std::max(childMaxWidth, maxLogicalWidth);
    }

    LayoutUnit floatLeftWidth;
    LayoutUnit floatRightWidth;
    auto nowrap = Style().TextWrapMode() == css::computed::TextWrapMode::NoWrap
                  && Style().WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::Collapse;
    for (auto &childBox : ChildrenOfType<RenderBox>(*this))
    {
      // Positioned children don't affect the min/max width. Legends in fieldsets are skipped here
      // since they compute outside of any one layout system. Other children excluded from
      // normal layout are only used with block flows, so it's ok to calculate them here.
      if (childBox.IsOutOfFlowPositioned() || childBox.IsExcludedAndPlacedInBorder())
      {
        continue;
      }

      const auto &childStyle = childBox.Style();
      // Either the box itself of its content avoids floats.
      auto childAvoidsFloats =
        childBox.AvoidsFloats() || (childBox.IsAnonymousBlock() && childBox.ChildrenInline());
      if (childBox.IsFloating() || childAvoidsFloats)
      {
        LayoutUnit floatTotalWidth = floatLeftWidth + floatRightWidth;
        auto childUsedClear = css::used::Clear(childBox);
        if (childUsedClear == css::used::ClearSide::Left || childUsedClear == css::used::ClearSide::Both)
        {
          maxLogicalWidth = std::max(floatTotalWidth, maxLogicalWidth);
          floatLeftWidth = 0_lu;
        }
        if (childUsedClear == css::used::ClearSide::Right || childUsedClear == css::used::ClearSide::Both)
        {
          maxLogicalWidth = std::max(floatTotalWidth, maxLogicalWidth);
          floatRightWidth = 0_lu;
        }
      }

      // A margin basically has three types: fixed, percentage, and auto (variable).
      // Auto and percentage margins simply become 0 when computing min/max width.
      // Fixed margins can be added in as is.
      LayoutUnit marginStart;
      LayoutUnit marginEnd;
      const auto &childZoomFactor = childStyle.UsedZoomForLength();
      if (auto fixedMarginStart = childStyle.MarginStart(Style().GetWritingMode()).TryFixed())
      {
        marginStart += LayoutUnit {fixedMarginStart->ResolveZoom(childZoomFactor)};
      }
      if (auto fixedMarginEnd = childStyle.MarginEnd(Style().GetWritingMode()).TryFixed())
      {
        marginEnd += LayoutUnit {fixedMarginEnd->ResolveZoom(childZoomFactor)};
      }
      auto margin = marginStart + marginEnd;

      LayoutUnit childMinPreferredLogicalWidth;
      LayoutUnit childMaxPreferredLogicalWidth;
      ComputeChildPreferredLogicalWidths(const_cast<RenderBox &>(childBox), childMinPreferredLogicalWidth,
                                         childMaxPreferredLogicalWidth);

      auto logicalWidth = childMinPreferredLogicalWidth + margin;
      minLogicalWidth = std::max(logicalWidth, minLogicalWidth);

      // IE ignores tables for calculation of nowrap. Makes some sense.
      if (nowrap && !childBox.IsRenderTable())
      {
        maxLogicalWidth = std::max(logicalWidth, maxLogicalWidth);
      }

      logicalWidth = childMaxPreferredLogicalWidth + margin;

      if (!childBox.IsFloating())
      {
        if (childAvoidsFloats)
        {
          // Determine a left and right max value based off whether or not the floats can fit in the
          // margins of the object.  For negative margins, we will attempt to overlap the float if the
          // negative margin is smaller than the float width.
          bool ltr = containingBlock->Style().GetWritingMode().IsLogicalLeftInlineStart();
          LayoutUnit marginLogicalLeft = ltr ? marginStart : marginEnd;
          LayoutUnit marginLogicalRight = ltr ? marginEnd : marginStart;
          LayoutUnit maxLeft = marginLogicalLeft > 0 ? std::max(floatLeftWidth, marginLogicalLeft)
                                                     : floatLeftWidth + marginLogicalLeft;
          LayoutUnit maxRight = marginLogicalRight > 0 ? std::max(floatRightWidth, marginLogicalRight)
                                                       : floatRightWidth + marginLogicalRight;
          logicalWidth = childMaxPreferredLogicalWidth + maxLeft + maxRight;
          logicalWidth = std::max(logicalWidth, floatLeftWidth + floatRightWidth);
        }
        else
        {
          maxLogicalWidth = std::max(floatLeftWidth + floatRightWidth, maxLogicalWidth);
        }
        floatLeftWidth = 0_lu;
        floatRightWidth = 0_lu;
      }

      if (childBox.IsFloating())
      {
        if (css::used::Float(childBox) == css::used::FloatSide::Left)
        {
          floatLeftWidth += logicalWidth;
        }
        else
        {
          floatRightWidth += logicalWidth;
        }
      }
      else
      {
        maxLogicalWidth = std::max(logicalWidth, maxLogicalWidth);
      }
    }

    // Always make sure these values are non-negative.
    minLogicalWidth = std::max(0_lu, minLogicalWidth);
    maxLogicalWidth = std::max(0_lu, maxLogicalWidth);

    maxLogicalWidth = std::max(floatLeftWidth + floatRightWidth, maxLogicalWidth);
  }

  void RenderBlock::ComputeChildIntrinsicLogicalWidths(RenderBox &child, LayoutUnit &minPreferredLogicalWidth,
                                                       LayoutUnit &maxPreferredLogicalWidth) const noexcept
  {
    minPreferredLogicalWidth = child.MinPreferredLogicalWidth();
    maxPreferredLogicalWidth = child.MaxPreferredLogicalWidth();
  }

  void RenderBlock::ComputeChildPreferredLogicalWidths(RenderBox &childBox,
                                                       LayoutUnit &minPreferredLogicalWidth,
                                                       LayoutUnit &maxPreferredLogicalWidth) const noexcept
  {
    if (childBox.IsHorizontalWritingMode() != IsHorizontalWritingMode())
    {
      // If the child is an orthogonal flow, child's height determines the width,
      // but the height is not available until layout.
      // http://dev.w3.org/csswg/css-writing-modes-3/#orthogonal-shrink-to-fit
      if (!childBox.NeedsLayout())
      {
        minPreferredLogicalWidth = childBox.LogicalHeight();
        maxPreferredLogicalWidth = childBox.LogicalHeight();
        return;
      }
      const auto &childBoxStyle = childBox.Style();
      if (auto fixedChildBoxStyleLogicalWidth = childBoxStyle.LogicalWidth().TryFixed();
          childBox.ShouldComputeLogicalHeightFromAspectRatio() && fixedChildBoxStyleLogicalWidth)
      {
        auto aspectRatioSize = BlockSizeFromAspectRatio(
          childBox.HorizontalBorderAndPaddingExtent(), childBox.VerticalBorderAndPaddingExtent(),
          LayoutUnit {childBoxStyle.LogicalAspectRatio()}.ToDouble(), childBoxStyle.BoxSizingForAspectRatio(),
          LayoutUnit {fixedChildBoxStyleLogicalWidth->ResolveZoom(childBoxStyle.UsedZoomForLength())},
          Style().AspectRatio(), IsRenderReplaced());
        minPreferredLogicalWidth = aspectRatioSize;
        maxPreferredLogicalWidth = aspectRatioSize;
        return;
      }
      auto logicalHeightWithoutLayout = childBox.ComputeLogicalHeightWithoutLayout();
      minPreferredLogicalWidth = logicalHeightWithoutLayout;
      maxPreferredLogicalWidth = logicalHeightWithoutLayout;
      return;
    }

    ComputeChildIntrinsicLogicalWidths(childBox, minPreferredLogicalWidth, maxPreferredLogicalWidth);

    // For non-replaced blocks if the inline size is min|max-content or a definite
    // size the min|max-content contribution is that size plus border, padding and
    // margin https://drafts.csswg.org/css-sizing/#block-intrinsic
    if (!Is<RenderBlock>(childBox))
    {
      return;
    }
    const auto &computedInlineSize = childBox.Style().LogicalWidth();
    if (computedInlineSize.IsMaxContent())
    {
      minPreferredLogicalWidth = maxPreferredLogicalWidth;
    }
    else if (computedInlineSize.IsMinContent())
    {
      maxPreferredLogicalWidth = minPreferredLogicalWidth;
    }
  }

  void RenderBlock::BeginUpdateScrollInfoAfterLayoutTransaction() noexcept
  {
    ++View().FrameView().LayoutContext().GetUpdateScrollInfoAfterLayoutTransaction().NestedCount;
  }

  void RenderBlock::EndAndCommitUpdateScrollInfoAfterLayoutTransaction() noexcept
  {
    auto *transaction = View().FrameView().LayoutContext().UpdateScrollInfoAfterLayoutTransactionIfExists();
    krys_debug_assert(transaction);
    if (--transaction->NestedCount)
    {
      return;
    }

    // Calling RenderLayer::updateScrollInfoAfterLayout() may cause its associated block to layout again and
    // updates its scroll info (i.e. call RenderBlock::updateScrollInfoAfterLayout()). We decrement the
    // nestedCount first so that all subsequent calls to RenderBlock::updateScrollInfoAfterLayout() are
    // dispatched immediately. That is, to ensure that such subsequent calls aren't added to |transaction|
    // while we are processing it.
    auto blocksToUpdate = List<RenderBlock *>(transaction->Blocks.begin(), transaction->Blocks.end());
    transaction->Blocks.clear();

    for (auto *block : blocksToUpdate)
    {
      if (block->HasControlClip() && block->HasRenderOverflow())
      {
        block->ClearLayoutOverflow();
      }
      if (block->HasNonVisibleOverflow())
      {
        block->Layer()->UpdateScrollInfoAfterLayout();
      }
    }
  }

  void RenderBlock::RemoveFromUpdateScrollInfoAfterLayoutTransaction() noexcept
  {
    if (auto *transaction =
          View().FrameView().LayoutContext().UpdateScrollInfoAfterLayoutTransactionIfExists())
    {
      transaction->Blocks.erase(this);
    }
  }

  void RenderBlock::UpdateScrollInfoAfterLayout() noexcept
  {
    auto hasNonVisibleOverflow = HasNonVisibleOverflow();

    if (IsDelayingUpdateScrollInfoAfterLayout(*this))
    {
      auto shouldUpdate = hasNonVisibleOverflow || HasControlClip();
      if (shouldUpdate)
      {
        View().FrameView().LayoutContext().UpdateScrollInfoAfterLayoutTransactionIfExists()->Blocks.insert(
          this);
        return;
      }
    }

    if (hasNonVisibleOverflow && Layer())
    {
      Layer()->UpdateScrollInfoAfterLayout();
    }
  }

  LayoutUnit RenderBlock::MarginIntrinsicLogicalWidthForChild(RenderBox &child) const noexcept
  {
    // A margin has three types: fixed, percentage, and auto (variable).
    // Auto and percentage margins become 0 when computing min/max width.
    // Fixed margins can be added in as is.
    auto &marginLeft = child.Style().MarginStart(GetWritingMode());
    auto &marginRight = child.Style().MarginEnd(GetWritingMode());
    const auto &zoomFactor = child.Style().UsedZoomForLength();
    LayoutUnit margin;
    if (auto fixedMarginLeft = marginLeft.TryFixed();
        fixedMarginLeft && !ShouldTrimChildMargin(css::computed::MarginTrimSide::InlineStart, child))
    {
      margin += fixedMarginLeft->ResolveZoom(zoomFactor);
    }
    if (auto fixedMarginRight = marginRight.TryFixed();
        fixedMarginRight && !ShouldTrimChildMargin(css::computed::MarginTrimSide::InlineEnd, child))
    {
      margin += fixedMarginRight->ResolveZoom(zoomFactor);
    }
    return margin;
  }

  bool RenderBlock::ComputePreferredWidthsForExcludedChildren(LayoutUnit &minWidth,
                                                              LayoutUnit &maxWidth) const noexcept
  {
    if (!IsFieldset())
    {
      return false;
    }
    auto *legend = FindFieldsetLegend();
    if (!legend)
    {
      return false;
    }

    legend->SetIsExcludedFromNormalLayout(true);
    ComputeChildPreferredLogicalWidths(*legend, minWidth, maxWidth);

    // These are added later, so they're taken out: the legend is outside the scrollable area.
    auto scrollbarWidth = IntrinsicScrollbarLogicalWidthIncludingGutter();
    minWidth -= scrollbarWidth;
    maxWidth -= scrollbarWidth;

    const auto &childStyle = legend->Style();
    const auto &zoomFactor = childStyle.UsedZoomForLength();
    LayoutUnit margin;
    if (auto fixedMarginStart = childStyle.MarginStart(GetWritingMode()).TryFixed())
    {
      margin += fixedMarginStart->ResolveZoom(zoomFactor);
    }
    if (auto fixedMarginEnd = childStyle.MarginEnd(GetWritingMode()).TryFixed())
    {
      margin += fixedMarginEnd->ResolveZoom(zoomFactor);
    }
    minWidth += margin;
    maxWidth += margin;
    return true;
  }

  LayoutUnit RenderBlock::LayoutOverflowLogicalBottom(const RenderBlock &renderer) noexcept
  {
    krys_debug_assert(Is<RenderGrid>(renderer) || Is<RenderFlexibleBox>(renderer));
    auto maxChildLogicalBottom = LayoutUnit {};
    for (auto &child : ChildrenOfType<RenderBox>(renderer))
    {
      if (child.IsOutOfFlowPositioned())
      {
        continue;
      }
      auto childLogicalBottom = renderer.LogicalTopForChild(child) + renderer.LogicalHeightForChild(child)
                                + renderer.MarginAfterForChild(child);
      maxChildLogicalBottom = std::max(maxChildLogicalBottom, childLogicalBottom);
    }
    return std::max(renderer.ClientLogicalBottom(), maxChildLogicalBottom + renderer.PaddingAfter());
  }

#pragma region Painting

  void RenderBlock::Paint(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    auto adjustedPaintOffset = paintOffset + Location();
    PaintPhase phase = paintInfo.Phase;

    // FIXME: Could eliminate the isDocumentElementRenderer() check if we fix background painting so that the
    // RenderView paints the root's background.
    auto visualContentIsClippedOut = [&](LayoutRect paintingRect)
    {
      if (IsDocumentElementRenderer())
      {
        return false;
      }

      if (paintInfo.PaintBehavior.contains(PaintBehavior::CompositedOverflowScrollContent) && HasLayer()
          && Layer()->UsesCompositedScrolling())
      {
        return false;
      }

      auto overflowBox = VisualOverflowRect();
      FlipForWritingMode(overflowBox);
      overflowBox.MoveBy(adjustedPaintOffset);
      return !overflowBox.Intersects(paintingRect);
    };

    if (visualContentIsClippedOut(paintInfo.Rect))
    {
      return;
    }

    bool pushedClip = PushContentsClip(paintInfo, adjustedPaintOffset);
    PaintObject(paintInfo, adjustedPaintOffset);
    if (pushedClip)
    {
      PopContentsClip(paintInfo, phase, adjustedPaintOffset);
    }

    // Our scrollbar widgets paint exactly when we tell them to, so that they work properly with z-index. We
    // paint after we painted the background/border, so that the scrollbars will sit above the
    // background/border.
    if (phase == PaintPhase::BlockBackground || phase == PaintPhase::ChildBlockBackground)
    {
      auto *layer = Layer();
      if (HasNonVisibleOverflow() && layer && layer->GetScrollableArea()
          && css::used::Visibility(Style()) == css::computed::Visibility::Visible
          && paintInfo.ShouldPaintWithinRoot(*this) && !paintInfo.PaintRootBackgroundOnly())
      {
        layer->GetScrollableArea()->PaintOverflowControls(paintInfo.Context(), paintInfo.PaintBehavior,
                                                          RoundedPointI(adjustedPaintOffset),
                                                          SnappedRectI(paintInfo.Rect));
      }
    }
  }

  bool RenderBlock::IsPointInOverflowControl(HitTestResult &result, const LayoutPoint &locationInContainer,
                                             const LayoutPoint &accumulatedOffset) noexcept
  {
    if (!ScrollsOverflow())
    {
      return false;
    }
    if (auto *scrollableArea = Layer() ? Layer()->GetScrollableArea() : nullptr)
    {
      return scrollableArea->HitTestOverflowControls(
        result, RoundedPointI(locationInContainer - ToLayoutSize(accumulatedOffset)));
    }
    return false;
  }

  PaintInfo RenderBlock::PaintInfoForBlockChildren(const PaintInfo &paintInfo) const noexcept
  {
    auto phaseForChildren = [&]
    {
      switch (paintInfo.Phase)
      {
        case PaintPhase::ChildOutlines:         return PaintPhase::Outline;
        case PaintPhase::ChildBlockBackgrounds: return PaintPhase::ChildBlockBackground;
        default:                                return paintInfo.Phase;
      }
    };

    PaintInfo paintInfoForChildren(paintInfo);
    paintInfoForChildren.Phase = phaseForChildren();
    paintInfoForChildren.UpdateSubtreePaintRootForChildren(this);

    // FIXME: Event regions (EventRegionIncludeBackground), once there are event regions.

    return paintInfoForChildren;
  }

  void RenderBlock::PaintContents(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    krys_debug_assert(!IsSkippedContentRoot(*this));

    if (ChildrenInline())
    {
      PaintInlineChildren(paintInfo, paintOffset);
    }
    else
    {
      PaintInfo paintInfoForChildren = PaintInfoForBlockChildren(paintInfo);
      PaintChildren(paintInfo, paintOffset, paintInfoForChildren);
    }
  }

  void RenderBlock::PaintChildren(PaintInfo &forSelf, const LayoutPoint &paintOffset,
                                  PaintInfo &paintInfoForChild) noexcept
  {
    krys_debug_assert(!IsSkippedContentRoot(*this));

    for (auto &child : ChildrenOfType<RenderBox>(*this))
    {
      if (!PaintChild(child, forSelf, paintOffset, paintInfoForChild))
      {
        return;
      }
    }
  }

  bool RenderBlock::PaintChild(RenderBox &child, PaintInfo &, const LayoutPoint &paintOffset,
                               PaintInfo &paintInfoForChild, PaintBlockType paintType) noexcept
  {
    krys_debug_assert(!IsSkippedContentRoot(*this));

    if (child.IsExcludedAndPlacedInBorder())
    {
      return true;
    }

    if (child.IsSkippedContent())
    {
      krys_debug_assert(child.IsColumnSpanner());
      return true;
    }

    LayoutPoint childPoint = FlipForWritingModeForChild(child, paintOffset);
    if (!child.HasSelfPaintingLayer() && !child.IsFloating())
    {
      if (paintType == PaintAsInlineBlock)
      {
        child.PaintAsInlineBlock(paintInfoForChild, childPoint);
      }
      else
      {
        child.Paint(paintInfoForChild, childPoint);
      }
    }

    return true;
  }

  void RenderBlock::PaintObject(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    PaintPhase paintPhase = paintInfo.Phase;
    auto shouldPaintContent = !IsSkippedContentRoot(*this);

    // 1. paint background, borders etc
    if ((paintPhase == PaintPhase::BlockBackground || paintPhase == PaintPhase::ChildBlockBackground)
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      if (HasVisibleBoxDecorations())
      {
        PaintBoxDecorations(paintInfo, paintOffset);
      }
    }

    // Legends are painted just above the border, before scrolling or clipping.
    if (shouldPaintContent
        && (paintPhase == PaintPhase::BlockBackground || paintPhase == PaintPhase::ChildBlockBackground
            || paintPhase == PaintPhase::Selection))
    {
      PaintExcludedChildrenInBorder(paintInfo, paintOffset);
    }

    if (paintPhase == PaintPhase::Mask
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      PaintMask(paintInfo, paintOffset);
      return;
    }

    if (paintPhase == PaintPhase::ClippingMask
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      PaintClippingMask(paintInfo, paintOffset);
      return;
    }

    // If just painting the root background, then return.
    if (paintInfo.PaintRootBackgroundOnly())
    {
      return;
    }

    // FIXME: The event region phase.

    // Adjust our painting position if we're inside a scrolled layer (e.g., an overflow:auto div).
    LayoutPoint scrolledOffset = paintOffset;
    scrolledOffset.MoveBy(-GetScrollPosition());

    if ((paintPhase == PaintPhase::BlockBackground || paintPhase == PaintPhase::ChildBlockBackground)
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      PaintColumnRules(paintInfo, scrolledOffset);
    }

    // Done with backgrounds, borders and column rules.
    if (paintPhase == PaintPhase::BlockBackground)
    {
      return;
    }

    // 2. paint contents
    if (shouldPaintContent)
    {
      if (paintPhase != PaintPhase::SelfOutline)
      {
        PaintContents(paintInfo, scrolledOffset);
      }
    }

    // 3. paint selection
    if (!GetDocument().Printing())
    {
      // Fill in gaps in selection on lines, between blocks and "empty space" when content is skipped.
      PaintSelection(paintInfo, scrolledOffset);
    }

    if (shouldPaintContent)
    {
      // 4. paint floats.
      if (paintPhase == PaintPhase::Float || paintPhase == PaintPhase::Selection
          || paintPhase == PaintPhase::TextClip || paintPhase == PaintPhase::EventRegion)
      {
        PaintFloats(paintInfo, scrolledOffset,
                    paintPhase == PaintPhase::Selection || paintPhase == PaintPhase::TextClip
                      || paintPhase == PaintPhase::EventRegion);
      }
    }

    // 5. paint outline.
    if ((paintPhase == PaintPhase::Outline || paintPhase == PaintPhase::SelfOutline) && HasOutline()
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      // Don't paint focus ring for anonymous block continuation because the
      // inline element having outline-style:auto paints the whole focus ring.
      PaintOutline(paintInfo, LayoutRect(paintOffset, Size()));
    }

    // 6. Continuation outlines (paintContinuationOutlines): there are no continuations, as blocks in inlines
    // are laid out in the inline's lines, so inlines paint their own outlines.

    // 7. paint caret.
    // If the caret's node's render object's containing block is this block, and the paint action is
    // PaintPhase::Foreground, then paint the caret.
    if (shouldPaintContent)
    {
      PaintCarets(paintInfo, paintOffset);
    }
  }

  void RenderBlock::PaintCarets(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    if (paintInfo.Phase == PaintPhase::Foreground)
    {
      PaintCaret(paintInfo, paintOffset, CaretType::CursorCaret);
      PaintCaret(paintInfo, paintOffset, CaretType::DragCaret);
    }
  }

  void RenderBlock::PaintCaret(PaintInfo &paintInfo, const LayoutPoint &paintOffset, CaretType type) noexcept
  {
    auto shouldPaintCaret = [&](RenderBlock *caretPainter, bool isContentEditable)
    {
      if (caretPainter != this)
      {
        return false;
      }

      return isContentEditable || GetDocument().GetSettings().CaretBrowsingEnabled;
    };

    switch (type)
    {
      case CaretType::CursorCaret:
      {
        auto &selection = GetDocument().Selection();
        auto *caretPainter = selection.CaretRendererWithoutUpdatingLayout();
        if (!caretPainter)
        {
          return;
        }

        bool isContentEditable = selection.Selection().HasEditableStyle();

        if (shouldPaintCaret(caretPainter, isContentEditable))
        {
          selection.PaintCaret(paintInfo.Context(), paintOffset);
        }
        break;
      }
      case CaretType::DragCaret:
      {
        auto *frame = GetDocument().Frame();
        if (!frame)
        {
          return;
        }

        auto &dragCaretController = frame->GetDragCaretController();
        auto *caretPainter = dragCaretController.CaretRenderer();
        if (!caretPainter)
        {
          return;
        }

        bool isContentEditable = dragCaretController.IsContentEditable();
        if (shouldPaintCaret(caretPainter, isContentEditable))
        {
          dragCaretController.PaintDragCaret(GetDocument().Frame(), paintInfo.Context(), paintOffset);
        }
        break;
      }
    }
  }

#pragma endregion

  Node *RenderBlock::NodeForHitTest() const noexcept
  {
    if (auto type = Style().GetPseudoElementType())
    {
      switch (*type)
      {
        case css::PseudoElementType::Backdrop:
          // If we're a ::backdrop pseudo-element, we should hit-test to the element that generated it.
          // This matches the behavior that other browsers have.
          for (auto &element : GetDocument().TopLayerElements())
          {
            if (!element->Renderer())
            {
              continue;
            }
            krys_debug_assert(element->Renderer()->BackdropRenderer());
            if (element->Renderer()->BackdropRenderer() == this)
            {
              return element.get();
            }
          }
          krys_debug_assert(false);
          break;

        default: break;
      }
    }

    return GetElement();
  }

  bool RenderBlock::HitTestChildren(const HitTestRequest &request, HitTestResult &result,
                                    const HitTestLocation &locationInContainer,
                                    const LayoutPoint &adjustedLocation, HitTestAction hitTestAction) noexcept
  {
    krys_debug_assert(!IsSkippedContentRoot(*this));

    // Hit test descendants first.
    const LayoutSize localOffset = ToLayoutSize(adjustedLocation);
    const LayoutSize scrolledOffset(localOffset - ToLayoutSize(LayoutPoint(GetScrollPosition())));

    if (hitTestAction == HitTestFloat
        && HitTestFloats(request, result, locationInContainer, ToLayoutPoint(scrolledOffset)))
    {
      return true;
    }
    if (HitTestContents(request, result, locationInContainer, ToLayoutPoint(scrolledOffset), hitTestAction))
    {
      UpdateHitTestResult(result, FlipForWritingMode(locationInContainer.Point() - localOffset));
      return true;
    }
    return false;
  }

  bool RenderBlock::NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                                const HitTestLocation &locationInContainer,
                                const LayoutPoint &accumulatedOffset, HitTestAction hitTestAction) noexcept
  {
    const LayoutPoint adjustedLocation(accumulatedOffset + Location());
    const LayoutSize localOffset = ToLayoutSize(adjustedLocation);

    // Check if we need to do anything at all.
    if (!HitTestVisualOverflow(locationInContainer, accumulatedOffset))
    {
      return false;
    }

    if ((hitTestAction == HitTestAction::HitTestBlockBackground
         || hitTestAction == HitTestAction::HitTestChildBlockBackground)
        && VisibleToHitTesting(&request)
        && IsPointInOverflowControl(result, locationInContainer.Point(), adjustedLocation))
    {
      UpdateHitTestResult(result, locationInContainer.Point() - localOffset);
      // FIXME: isPointInOverflowControl() doesn't handle rect-based tests yet.
      if (result.AddNodeToListBasedTestResult(NodeForHitTest(), request, locationInContainer)
          == HitTestProgress::Stop)
      {
        return true;
      }
    }

    if (!HitTestClipPath(locationInContainer, accumulatedOffset))
    {
      return false;
    }

    auto shouldHittestContent = !IsSkippedContentRoot(*this);
    if (shouldHittestContent)
    {
      // If we have clipping, then we can't have any spillout.
      bool useClip = HasControlClip() || HasNonVisibleOverflow();
      bool checkChildren =
        !useClip
        || (HasControlClip()
              ? locationInContainer.Intersects(ControlClipRect(adjustedLocation))
              : locationInContainer.Intersects(OverflowClipRect(
                  adjustedLocation, OverlayScrollbarSizeRelevancy::IncludeOverlayScrollbarSize)));
      if (checkChildren
          && HitTestChildren(request, result, locationInContainer, adjustedLocation, hitTestAction))
      {
        return true;
      }

      if (!checkChildren
          && HitTestExcludedChildrenInBorder(request, result, locationInContainer, adjustedLocation,
                                             hitTestAction))
      {
        return true;
      }
    }

    if (!HitTestBorderRadius(locationInContainer, accumulatedOffset))
    {
      return false;
    }

    // Now hit test our background
    if (hitTestAction == HitTestBlockBackground || hitTestAction == HitTestChildBlockBackground)
    {
      LayoutRect boundsRect(adjustedLocation, Size());
      if (VisibleToHitTesting(&request) && locationInContainer.Intersects(boundsRect))
      {
        UpdateHitTestResult(result, FlipForWritingMode(locationInContainer.Point() - localOffset));
        if (result.AddNodeToListBasedTestResult(NodeForHitTest(), request, locationInContainer, boundsRect)
            == HitTestProgress::Stop)
        {
          return true;
        }
      }
    }

    return false;
  }

  bool RenderBlock::HitTestContents(const HitTestRequest &request, HitTestResult &result,
                                    const HitTestLocation &locationInContainer,
                                    const LayoutPoint &accumulatedOffset,
                                    HitTestAction hitTestAction) noexcept
  {
    if (ChildrenInline() && !IsRenderTable())
    {
      if (Style().UsedContentVisibility() != css::computed::ContentVisibility::Visible)
      {
        return false;
      }
      return HitTestInlineChildren(request, result, locationInContainer, accumulatedOffset, hitTestAction);
    }

    // Hit test our children.
    HitTestAction childHitTest = hitTestAction;
    if (hitTestAction == HitTestChildBlockBackgrounds)
    {
      childHitTest = HitTestChildBlockBackground;
    }
    for (auto *child = LastChildBox(); child; child = child->PreviousSiblingBox())
    {
      LayoutPoint childPoint = FlipForWritingModeForChild(*child, accumulatedOffset);
      if (!child->HasSelfPaintingLayer() && !child->IsFloating()
          && child->NodeAtPoint(request, result, locationInContainer, childPoint, childHitTest))
      {
        return true;
      }
    }

    return false;
  }

  namespace
  {
    KRYS_NODISCARD bool IsEditingBoundary(RenderElement *ancestor, RenderBox &child) noexcept
    {
      krys_debug_assert(!ancestor || ancestor->NonPseudoElement());
      krys_debug_assert(child.NonPseudoElement());
      return !ancestor || !ancestor->Parent() || (ancestor->HasLayer() && ancestor->Parent()->IsRenderView())
             || ancestor->NonPseudoElement()->HasEditableStyle()
                  == child.NonPseudoElement()->HasEditableStyle();
    }
  }

  PositionWithAffinity
    PositionForPointRespectingEditingBoundaries(RenderBlock &parent, RenderBox &child,
                                                const LayoutPoint &pointInParentCoordinates,
                                                HitTestSource source) noexcept
  {
    LayoutPoint childLocation = child.Location();
    if (child.IsInFlowPositioned())
    {
      childLocation += child.OffsetForInFlowPosition();
    }

    // FIXME: This is wrong if the child's writing-mode is different from the parent's.
    LayoutPoint pointInChildCoordinates(ToLayoutPoint(pointInParentCoordinates - childLocation));

    // If this is an anonymous renderer, we just recur normally
    auto *childElement = child.NonPseudoElement();
    if (!childElement)
    {
      return child.PositionForPoint(pointInChildCoordinates, source);
    }

    // Otherwise, first make sure that the editability of the parent and child agree.
    // If they don't agree, then we return a visible position just before or after the child
    RenderElement *ancestor = &parent;
    while (ancestor && !ancestor->NonPseudoElement())
    {
      ancestor = ancestor->Parent();
    }

    // If we can't find an ancestor to check editability on, or editability is unchanged, we recur like normal
    if (IsEditingBoundary(ancestor, child))
    {
      return child.PositionForPoint(pointInChildCoordinates, source);
    }

    // Otherwise return before or after the child, depending on if the click was to the logical left or
    // logical right of the child
    LayoutUnit childMiddle = parent.LogicalWidthForChild(child) / 2;
    LayoutUnit logicalLeft =
      parent.IsHorizontalWritingMode() ? pointInChildCoordinates.X() : pointInChildCoordinates.Y();
    if (logicalLeft < childMiddle)
    {
      return ancestor->CreatePositionWithAffinity(static_cast<int32>(dom::TreeQueries::Index(*childElement)),
                                                  Affinity::Downstream);
    }
    return ancestor->CreatePositionWithAffinity(
      static_cast<int32>(dom::TreeQueries::Index(*childElement) + 1), Affinity::Upstream);
  }

  PositionWithAffinity RenderBlock::PositionForPointWithInlineChildren(const LayoutPoint &,
                                                                       HitTestSource) noexcept
  {
    krys_unreachable();
  }

  namespace
  {
    KRYS_NODISCARD bool IsChildHitTestCandidate(const RenderBox &box, HitTestSource source) noexcept
    {
      auto visibility =
        source == HitTestSource::Script ? box.Style().Visibility() : css::used::Visibility(box.Style());
      return box.Height() && visibility == css::computed::Visibility::Visible && !box.IsOutOfFlowPositioned()
             && !box.IsRenderFragmentedFlow();
    }

    // Valid candidates in a fragmented flow must be rendered by the fragment.
    KRYS_NODISCARD bool IsChildHitTestCandidate(const RenderBox &box, const RenderFragmentContainer *fragment,
                                                const LayoutPoint &point, HitTestSource source) noexcept
    {
      if (!IsChildHitTestCandidate(box, source))
      {
        return false;
      }
      if (!fragment)
      {
        return true;
      }
      const auto *block = DynamicDowncast<RenderBlock>(box);
      if (!block)
      {
        block = box.ContainingBlock();
      }
      return block->FragmentAtBlockOffset(point.Y()) == fragment;
    }
  }

  PositionWithAffinity RenderBlock::PositionForPoint(const LayoutPoint &point, HitTestSource source,
                                                     const RenderFragmentContainer *fragment) noexcept
  {
    if (IsRenderTable())
    {
      return RenderBox::PositionForPoint(point, source, fragment);
    }

    if (IsBlockLevelReplacedOrAtomicInline())
    {
      // FIXME: This seems wrong when the object's writing-mode doesn't match the line's writing-mode.
      LayoutUnit pointLogicalLeft = IsHorizontalWritingMode() ? point.X() : point.Y();
      LayoutUnit pointLogicalTop = IsHorizontalWritingMode() ? point.Y() : point.X();

      if (pointLogicalTop < 0)
      {
        return CreatePositionWithAffinity(CaretMinOffset(), Affinity::Downstream);
      }
      if (pointLogicalLeft >= LogicalWidth())
      {
        return CreatePositionWithAffinity(CaretMaxOffset(), Affinity::Downstream);
      }
      if (pointLogicalTop < 0)
      {
        return CreatePositionWithAffinity(CaretMinOffset(), Affinity::Downstream);
      }
      if (pointLogicalTop >= LogicalHeight())
      {
        return CreatePositionWithAffinity(CaretMaxOffset(), Affinity::Downstream);
      }
    }
    if (IsRenderFlexibleBox() || IsRenderGrid())
    {
      return RenderBox::PositionForPoint(point, source, fragment);
    }

    LayoutPoint pointInContents = point;
    OffsetForContents(pointInContents);
    LayoutPoint pointInLogicalContents(pointInContents);
    if (!IsHorizontalWritingMode())
    {
      pointInLogicalContents = pointInLogicalContents.TransposedPoint();
    }

    if (ChildrenInline())
    {
      return PositionForPointWithInlineChildren(pointInLogicalContents, source);
    }

    RenderBox *lastCandidateBox = LastChildBox();

    if (!fragment)
    {
      fragment = FragmentAtBlockOffset(pointInLogicalContents.Y());
    }

    while (lastCandidateBox
           && !IsChildHitTestCandidate(*lastCandidateBox, fragment, pointInLogicalContents, source))
    {
      lastCandidateBox = lastCandidateBox->PreviousSiblingBox();
    }

    bool blocksAreFlipped = GetWritingMode().IsBlockFlipped();
    if (lastCandidateBox)
    {
      if (pointInLogicalContents.Y() > LogicalTopForChild(*lastCandidateBox)
          || (!blocksAreFlipped && pointInLogicalContents.Y() == LogicalTopForChild(*lastCandidateBox)))
      {
        return PositionForPointRespectingEditingBoundaries(*this, *lastCandidateBox, pointInContents, source);
      }

      for (auto *childBox = FirstChildBox(); childBox; childBox = childBox->NextSiblingBox())
      {
        if (!IsChildHitTestCandidate(*childBox, fragment, pointInLogicalContents, source))
        {
          continue;
        }
        auto childLogicalBottom = LogicalTopForChild(*childBox) + LogicalHeightForChild(*childBox);
        if (auto *blockFlow = DynamicDowncast<RenderBlockFlow>(*childBox))
        {
          childLogicalBottom = std::max(childLogicalBottom, blockFlow->LowestFloatLogicalBottom());
        }
        // We hit child if our click is above the bottom of its padding box (like IE6/7 and FF3).
        if (pointInLogicalContents.Y() < childLogicalBottom
            || (blocksAreFlipped && pointInLogicalContents.Y() == childLogicalBottom))
        {
          return PositionForPointRespectingEditingBoundaries(*this, *childBox, pointInContents, source);
        }
      }
    }

    // We only get here if there are no hit test candidate children below the click.
    return RenderBox::PositionForPoint(point, source, fragment);
  }

  LayoutUnit RenderBlock::TextIndentOffset() const noexcept
  {
    LayoutUnit cw;
    if (Style().TextIndent().Length.IsPercentOrCalculated())
    {
      cw = ContentBoxLogicalWidth();
    }
    return css::ToUsed<LayoutUnit>(Style().TextIndent().Length, cw, Style().UsedZoomForLength());
  }

  void RenderBlock::OffsetForContents(LayoutPoint &offset) const noexcept
  {
    offset = FlipForWritingMode(offset);
    offset += ToLayoutSize(LayoutPoint(GetScrollPosition()));
    offset = FlipForWritingMode(offset);
  }

#pragma region Selection

  namespace
  {
    void ClipOutOutOfFlowBoxes(const PaintInfo *paintInfo, const LayoutPoint &offset,
                               TrackedRendererListHashSet *outOfFlowBoxes) noexcept
    {
      if (!outOfFlowBoxes)
      {
        return;
      }

      for (auto *renderer : *outOfFlowBoxes)
      {
        paintInfo->Context().ClipOut(
          RectF(RectI(offset.X().ToInt() + renderer->X().ToInt(), offset.Y().ToInt() + renderer->Y().ToInt(),
                      renderer->Width().ToInt(), renderer->Height().ToInt())));
      }
    }
  }

  LayoutUnit BlockDirectionOffset(const RenderBlock &rootBlock,
                                  const LayoutSize &offsetFromRootBlock) noexcept
  {
    return rootBlock.IsHorizontalWritingMode() ? offsetFromRootBlock.Height() : offsetFromRootBlock.Width();
  }

  LayoutUnit InlineDirectionOffset(const RenderBlock &rootBlock,
                                   const LayoutSize &offsetFromRootBlock) noexcept
  {
    return rootBlock.IsHorizontalWritingMode() ? offsetFromRootBlock.Width() : offsetFromRootBlock.Height();
  }

  bool RenderBlock::ShouldPaintSelectionGaps() const noexcept
  {
    return SelectionState() != HighlightState::None
           && css::used::Visibility(Style()) == css::computed::Visibility::Visible && IsSelectionRoot();
  }

  bool RenderBlock::IsSelectionRoot() const noexcept
  {
    if (IsPseudoElement())
    {
      return false;
    }
    krys_debug_assert(GetElement() || IsAnonymous());

    // FIXME: Eventually tables should have to learn how to fill gaps between cells, at least in simple
    // non-spanning cases.
    if (IsRenderTable())
    {
      return false;
    }

    if (IsBody() || IsDocumentElementRenderer() || HasNonVisibleOverflow() || IsPositioned() || IsFloating()
        || IsRenderTableCell() || IsNonReplacedAtomicInlineLevelBox() || IsTransformed() || HasMask()
        || IsWritingModeRoot() || IsRenderFragmentedFlow()
        || Style().ColumnSpan() == css::computed::ColumnSpan::All || IsInFlowFlexChild() || IsGridItem())
    {
      return true;
    }

    if (auto *start = View().Selection().Start())
    {
      auto *startElement = start->GetNode();
      if (startElement && startElement->RootEditableElement() == GetElement())
      {
        return true;
      }
    }

    return false;
  }

  GapRects RenderBlock::SelectionGapRectsForRepaint(const RenderLayerModelObject *repaintContainer) noexcept
  {
    krys_debug_assert(!NeedsLayout());

    if (!ShouldPaintSelectionGaps())
    {
      return {};
    }

    PointF containerPoint = LocalToContainerPoint(PointF(), repaintContainer);
    LayoutPoint offsetFromRepaintContainer(containerPoint - ToSizeF(PointF(GetScrollPosition())));

    LogicalSelectionOffsetCaches cache(*this);
    LayoutUnit lastTop;
    LayoutUnit lastLeft = LogicalLeftSelectionOffset(*this, lastTop, cache);
    LayoutUnit lastRight = LogicalRightSelectionOffset(*this, lastTop, cache);

    return SelectionGaps(*this, offsetFromRepaintContainer, LayoutSize(), lastTop, lastLeft, lastRight,
                         cache);
  }

  void RenderBlock::PaintSelection(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    if (ShouldPaintSelectionGaps() && paintInfo.Phase == PaintPhase::Foreground)
    {
      LogicalSelectionOffsetCaches cache(*this);
      LayoutUnit lastTop;
      LayoutUnit lastLeft = LogicalLeftSelectionOffset(*this, lastTop, cache);
      LayoutUnit lastRight = LogicalRightSelectionOffset(*this, lastTop, cache);
      GraphicsContextStateSaver stateSaver(paintInfo.Context());

      LayoutRect gapRectsBounds =
        SelectionGaps(*this, paintOffset, LayoutSize(), lastTop, lastLeft, lastRight, cache, &paintInfo);
      if (!gapRectsBounds.IsEmpty())
      {
        if (auto *layer = EnclosingLayer())
        {
          gapRectsBounds.MoveBy(-paintOffset);
          if (!HasLayer())
          {
            LayoutRect localBounds(gapRectsBounds);
            FlipForWritingMode(localBounds);
            gapRectsBounds = LayoutRect(
              LocalToContainerQuad(QuadF(RectF(localBounds)), &layer->Renderer()).EnclosingBoundingBox());
            if (auto *layerBox = DynamicDowncast<RenderBox>(layer->Renderer()))
            {
              gapRectsBounds.MoveBy(LayoutPoint(layerBox->GetScrollPosition()));
            }
          }
          layer->AddBlockSelectionGapsBounds(gapRectsBounds);
        }
      }
    }
  }

  LayoutRect RenderBlock::LogicalRectToPhysicalRect(const LayoutPoint &rootBlockPhysicalPosition,
                                                    const LayoutRect &logicalRect) const noexcept
  {
    LayoutRect result;
    if (IsHorizontalWritingMode())
    {
      result = logicalRect;
    }
    else
    {
      result = LayoutRect(logicalRect.Y(), logicalRect.X(), logicalRect.Height(), logicalRect.Width());
    }
    FlipForWritingMode(result);
    result.MoveBy(rootBlockPhysicalPosition);
    return result;
  }

  GapRects RenderBlock::SelectionGaps(RenderBlock &rootBlock, const LayoutPoint &rootBlockPhysicalPosition,
                                      const LayoutSize &offsetFromRootBlock, LayoutUnit &lastLogicalTop,
                                      LayoutUnit &lastLogicalLeft, LayoutUnit &lastLogicalRight,
                                      const LogicalSelectionOffsetCaches &cache,
                                      const PaintInfo *paintInfo) noexcept
  {
    // IMPORTANT: Callers of this method that intend for painting to happen need to do a save/restore.
    // Clip out floating and positioned objects when painting selection gaps.
    if (paintInfo)
    {
      // Note that we don't clip out overflow for positioned objects.  We just stick to the border box.
      LayoutRect flippedBlockRect(offsetFromRootBlock.Width(), offsetFromRootBlock.Height(), Width(),
                                  Height());
      rootBlock.FlipForWritingMode(flippedBlockRect);
      flippedBlockRect.MoveBy(rootBlockPhysicalPosition);
      ClipOutOutOfFlowBoxes(paintInfo, flippedBlockRect.Location(), OutOfFlowBoxes());
      // The <body> must make sure to examine its containingBlock's positioned objects.
      if (IsBody() || IsDocumentElementRenderer())
      {
        for (auto *cb = ContainingBlock(); cb && !Is<RenderView>(*cb); cb = cb->ContainingBlock())
        {
          // FIXME: Not right for flipped writing modes.
          ClipOutOutOfFlowBoxes(paintInfo, LayoutPoint(cb->X(), cb->Y()), cb->OutOfFlowBoxes());
        }
      }
      ClipOutFloatingBoxes(rootBlock, paintInfo, rootBlockPhysicalPosition, offsetFromRootBlock);
    }

    // FIXME: overflow: auto/scroll fragments need more math here, since painting in the border box is
    // different from painting in the padding box (one is scrolled, the other is fixed).
    if (!Is<RenderBlockFlow>(*this))
    {
      // FIXME: Make multi-column selection gap filling work someday.
      return {};
    }

    if (IsFlexItem() || IsGridItem())
    {
      // FIXME: Adding a selection gap to these blocks would produce correct (visual) result only if we could
      // also paint selection gaps between them, as we do for blocks in a BFC. Returning an empty gap rect
      // here means we only paint the selection over the content, as opposed to expand it all the way to the
      // end of the container.
      return {};
    }

    if (IsTransformed() || Style().ColumnSpan() == css::computed::ColumnSpan::All || IsRenderFragmentedFlow())
    {
      // FIXME: We should learn how to gap fill multiple columns and transforms eventually.
      lastLogicalTop = BlockDirectionOffset(rootBlock, offsetFromRootBlock) + LogicalHeight();
      lastLogicalLeft = LogicalLeftSelectionOffset(rootBlock, LogicalHeight(), cache);
      lastLogicalRight = LogicalRightSelectionOffset(rootBlock, LogicalHeight(), cache);
      return {};
    }

    GapRects result;
    if (ChildrenInline())
    {
      result = InlineSelectionGaps(rootBlock, rootBlockPhysicalPosition, offsetFromRootBlock, lastLogicalTop,
                                   lastLogicalLeft, lastLogicalRight, cache, paintInfo);
    }
    else
    {
      result = BlockSelectionGaps(rootBlock, rootBlockPhysicalPosition, offsetFromRootBlock, lastLogicalTop,
                                  lastLogicalLeft, lastLogicalRight, cache, paintInfo);
    }

    // Fill the vertical gap all the way to the bottom of our block if the selection extends past our block.
    if (&rootBlock == this
        && (SelectionState() != HighlightState::Both && SelectionState() != HighlightState::End))
    {
      result.UniteCenter(BlockSelectionGap(rootBlock, rootBlockPhysicalPosition, offsetFromRootBlock,
                                           lastLogicalTop, lastLogicalLeft, lastLogicalRight, LogicalHeight(),
                                           cache, paintInfo));
    }

    return result;
  }

  GapRects RenderBlock::InlineSelectionGaps(RenderBlock &, const LayoutPoint &, const LayoutSize &,
                                            LayoutUnit &, LayoutUnit &, LayoutUnit &,
                                            const LogicalSelectionOffsetCaches &, const PaintInfo *) noexcept
  {
    krys_debug_assert(false);
    return {};
  }

  GapRects RenderBlock::BlockSelectionGaps(RenderBlock &rootBlock,
                                           const LayoutPoint &rootBlockPhysicalPosition,
                                           const LayoutSize &offsetFromRootBlock, LayoutUnit &lastLogicalTop,
                                           LayoutUnit &lastLogicalLeft, LayoutUnit &lastLogicalRight,
                                           const LogicalSelectionOffsetCaches &cache,
                                           const PaintInfo *paintInfo) noexcept
  {
    krys_debug_assert(!IsSkippedContent());

    if (IsSkippedContentRoot(*this))
    {
      return {};
    }

    // Jump right to the first block child that contains some selected objects.
    RenderBox *curr;
    for (curr = FirstChildBox(); curr && curr->SelectionState() == HighlightState::None;
         curr = curr->NextSiblingBox())
    {
    }

    if (!curr)
    {
      return {};
    }

    LogicalSelectionOffsetCaches childCache(*this, cache);

    GapRects result;
    for (bool sawSelectionEnd = false; curr && !sawSelectionEnd; curr = curr->NextSiblingBox())
    {
      HighlightState childState = curr->SelectionState();
      if (childState == HighlightState::Both || childState == HighlightState::End)
      {
        sawSelectionEnd = true;
      }

      if (curr->IsFloatingOrOutOfFlowPositioned())
      {
        continue; // We must be a normal flow object in order to even be considered.
      }

      if (curr->IsInFlowPositioned() && curr->HasLayer())
      {
        // If the relposition offset is anything other than 0, then treat this just like an absolute
        // positioned element. Just disregard it completely.
        LayoutSize relOffset = curr->Layer()->OffsetForInFlowPosition();
        if (relOffset.Width() || relOffset.Height())
        {
          continue;
        }
      }

      // FIXME: Eventually we won't special-case table and other layout roots like this.
      auto propagatesSelectionToChildren =
        Is<RenderTable>(*curr) || Is<RenderFlexibleBox>(*curr) || Is<RenderGrid>(*curr);
      auto paintsOwnSelection = curr->ShouldPaintSelectionGaps() || propagatesSelectionToChildren;
      bool fillBlockGaps =
        paintsOwnSelection || (curr->CanBeSelectionLeaf() && childState != HighlightState::None);
      if (fillBlockGaps)
      {
        // We need to fill the vertical gap above this object.
        if (childState == HighlightState::End || childState == HighlightState::Inside)
        {
          // Fill the gap above the object.
          result.UniteCenter(BlockSelectionGap(rootBlock, rootBlockPhysicalPosition, offsetFromRootBlock,
                                               lastLogicalTop, lastLogicalLeft, lastLogicalRight,
                                               curr->LogicalTop(), cache, paintInfo));
        }

        // Only fill side gaps for objects that paint their own selection if we know for sure the selection is
        // going to extend all the way *past* our object.  We know this if the selection did not end inside
        // our object.
        if (paintsOwnSelection && (childState == HighlightState::Start || sawSelectionEnd))
        {
          childState = HighlightState::None;
        }

        // Fill side gaps on this object based off its state.
        bool leftGap;
        bool rightGap;
        GetSelectionGapInfo(childState, leftGap, rightGap);

        if (leftGap)
        {
          result.UniteLeft(LogicalLeftSelectionGap(rootBlock, rootBlockPhysicalPosition, offsetFromRootBlock,
                                                   this, curr->LogicalLeft(), curr->LogicalTop(),
                                                   curr->LogicalHeight(), cache, paintInfo));
        }
        if (rightGap)
        {
          result.UniteRight(LogicalRightSelectionGap(
            rootBlock, rootBlockPhysicalPosition, offsetFromRootBlock, this, curr->LogicalRight(),
            curr->LogicalTop(), curr->LogicalHeight(), cache, paintInfo));
        }

        // Update lastLogicalTop to be just underneath the object.  lastLogicalLeft and lastLogicalRight
        // extend as far as they can without bumping into floating or positioned objects.  Ideally they will
        // go right up to the border of the root selection block.
        lastLogicalTop = BlockDirectionOffset(rootBlock, offsetFromRootBlock) + curr->LogicalBottom();
        lastLogicalLeft = LogicalLeftSelectionOffset(rootBlock, curr->LogicalBottom(), cache);
        lastLogicalRight = LogicalRightSelectionOffset(rootBlock, curr->LogicalBottom(), cache);
      }
      else if (childState != HighlightState::None)
      {
        if (auto *renderBlock = DynamicDowncast<RenderBlock>(*curr))
        {
          // We must be a block that has some selected object inside it, so recur.
          result.Unite(renderBlock->SelectionGaps(
            rootBlock, rootBlockPhysicalPosition,
            LayoutSize(offsetFromRootBlock.Width() + curr->X(), offsetFromRootBlock.Height() + curr->Y()),
            lastLogicalTop, lastLogicalLeft, lastLogicalRight, childCache, paintInfo));
        }
      }
    }
    return result;
  }

  LayoutRect RenderBlock::BlockSelectionGap(RenderBlock &rootBlock,
                                            const LayoutPoint &rootBlockPhysicalPosition,
                                            const LayoutSize &offsetFromRootBlock, LayoutUnit lastLogicalTop,
                                            LayoutUnit lastLogicalLeft, LayoutUnit lastLogicalRight,
                                            LayoutUnit logicalBottom,
                                            const LogicalSelectionOffsetCaches &cache,
                                            const PaintInfo *paintInfo) noexcept
  {
    LayoutUnit logicalTop = lastLogicalTop;
    LayoutUnit logicalHeight =
      BlockDirectionOffset(rootBlock, offsetFromRootBlock) + logicalBottom - logicalTop;
    if (logicalHeight <= 0)
    {
      return {};
    }

    // Get the selection offsets for the bottom of the gap
    LayoutUnit logicalLeft =
      std::max(lastLogicalLeft, LogicalLeftSelectionOffset(rootBlock, logicalBottom, cache));
    LayoutUnit logicalRight =
      std::min(lastLogicalRight, LogicalRightSelectionOffset(rootBlock, logicalBottom, cache));
    LayoutUnit logicalWidth = logicalRight - logicalLeft;
    if (logicalWidth <= 0)
    {
      return {};
    }

    LayoutRect gapRect = rootBlock.LogicalRectToPhysicalRect(
      rootBlockPhysicalPosition, LayoutRect(logicalLeft, logicalTop, logicalWidth, logicalHeight));
    if (paintInfo)
    {
      paintInfo->Context().FillRect(SnapRectToDevicePixels(gapRect, GetDocument().DeviceScaleFactor()),
                                    SelectionBackgroundColor());
    }
    return gapRect;
  }

  LayoutRect RenderBlock::LogicalLeftSelectionGap(RenderBlock &rootBlock,
                                                  const LayoutPoint &rootBlockPhysicalPosition,
                                                  const LayoutSize &offsetFromRootBlock,
                                                  RenderElement *selObj, LayoutUnit logicalLeft,
                                                  LayoutUnit logicalTop, LayoutUnit logicalHeight,
                                                  const LogicalSelectionOffsetCaches &cache,
                                                  const PaintInfo *paintInfo) noexcept
  {
    LayoutUnit rootBlockLogicalTop = BlockDirectionOffset(rootBlock, offsetFromRootBlock) + logicalTop;
    LayoutUnit rootBlockLogicalLeft =
      std::max(LogicalLeftSelectionOffset(rootBlock, logicalTop, cache),
               LogicalLeftSelectionOffset(rootBlock, logicalTop + logicalHeight, cache));
    LayoutUnit rootBlockLogicalRight =
      std::min(InlineDirectionOffset(rootBlock, offsetFromRootBlock) + logicalLeft,
               std::min(LogicalRightSelectionOffset(rootBlock, logicalTop, cache),
                        LogicalRightSelectionOffset(rootBlock, logicalTop + logicalHeight, cache)));
    LayoutUnit rootBlockLogicalWidth = rootBlockLogicalRight - rootBlockLogicalLeft;
    if (rootBlockLogicalWidth <= 0)
    {
      return {};
    }

    LayoutRect gapRect = rootBlock.LogicalRectToPhysicalRect(
      rootBlockPhysicalPosition,
      LayoutRect(rootBlockLogicalLeft, rootBlockLogicalTop, rootBlockLogicalWidth, logicalHeight));
    if (paintInfo)
    {
      paintInfo->Context().FillRect(SnapRectToDevicePixels(gapRect, GetDocument().DeviceScaleFactor()),
                                    selObj->SelectionBackgroundColor());
    }
    return gapRect;
  }

  LayoutRect RenderBlock::LogicalRightSelectionGap(RenderBlock &rootBlock,
                                                   const LayoutPoint &rootBlockPhysicalPosition,
                                                   const LayoutSize &offsetFromRootBlock,
                                                   RenderElement *selObj, LayoutUnit logicalRight,
                                                   LayoutUnit logicalTop, LayoutUnit logicalHeight,
                                                   const LogicalSelectionOffsetCaches &cache,
                                                   const PaintInfo *paintInfo) noexcept
  {
    LayoutUnit rootBlockLogicalTop = BlockDirectionOffset(rootBlock, offsetFromRootBlock) + logicalTop;
    LayoutUnit rootBlockLogicalLeft =
      std::max(InlineDirectionOffset(rootBlock, offsetFromRootBlock) + logicalRight,
               std::max(LogicalLeftSelectionOffset(rootBlock, logicalTop, cache),
                        LogicalLeftSelectionOffset(rootBlock, logicalTop + logicalHeight, cache)));
    LayoutUnit rootBlockLogicalRight =
      std::min(LogicalRightSelectionOffset(rootBlock, logicalTop, cache),
               LogicalRightSelectionOffset(rootBlock, logicalTop + logicalHeight, cache));
    LayoutUnit rootBlockLogicalWidth = rootBlockLogicalRight - rootBlockLogicalLeft;
    if (rootBlockLogicalWidth <= 0)
    {
      return {};
    }

    LayoutRect gapRect = rootBlock.LogicalRectToPhysicalRect(
      rootBlockPhysicalPosition,
      LayoutRect(rootBlockLogicalLeft, rootBlockLogicalTop, rootBlockLogicalWidth, logicalHeight));
    if (paintInfo)
    {
      paintInfo->Context().FillRect(SnapRectToDevicePixels(gapRect, GetDocument().DeviceScaleFactor()),
                                    selObj->SelectionBackgroundColor());
    }
    return gapRect;
  }

  void RenderBlock::GetSelectionGapInfo(HighlightState state, bool &leftGap, bool &rightGap) const noexcept
  {
    bool ltr = GetWritingMode().IsLogicalLeftInlineStart();
    leftGap = (state == HighlightState::Inside) || (state == HighlightState::End && ltr)
              || (state == HighlightState::Start && !ltr);
    rightGap = (state == HighlightState::Inside) || (state == HighlightState::Start && ltr)
               || (state == HighlightState::End && !ltr);
  }

  LayoutUnit RenderBlock::LogicalLeftSelectionOffset(RenderBlock &rootBlock, LayoutUnit position,
                                                     const LogicalSelectionOffsetCaches &cache) noexcept
  {
    LayoutUnit logicalLeft = LogicalLeftOffsetForLine(position);
    if (logicalLeft == LogicalLeftOffsetForContent())
    {
      // The border can potentially be further extended by our ContainingBlock().
      if (&rootBlock != this)
      {
        return cache.GetContainingBlockInfo(*this).LogicalLeftSelectionOffset(rootBlock,
                                                                              position + LogicalTop());
      }
      return logicalLeft;
    }

    RenderBlock *cb = this;
    const LogicalSelectionOffsetCaches *currentCache = &cache;
    while (cb != &rootBlock)
    {
      logicalLeft += cb->LogicalLeft();

      krys_debug_assert(currentCache);
      const auto &info = currentCache->GetContainingBlockInfo(*cb);
      cb = info.Block();
      if (!cb)
      {
        break;
      }
      currentCache = info.Cache();
    }
    return logicalLeft;
  }

  LayoutUnit RenderBlock::LogicalRightSelectionOffset(RenderBlock &rootBlock, LayoutUnit position,
                                                      const LogicalSelectionOffsetCaches &cache) noexcept
  {
    LayoutUnit logicalRight = LogicalRightOffsetForLine(position);
    if (logicalRight == LogicalRightOffsetForContent())
    {
      // The border can potentially be further extended by our ContainingBlock().
      if (&rootBlock != this)
      {
        return cache.GetContainingBlockInfo(*this).LogicalRightSelectionOffset(rootBlock,
                                                                               position + LogicalTop());
      }
      return logicalRight;
    }

    RenderBlock *cb = this;
    const LogicalSelectionOffsetCaches *currentCache = &cache;
    while (cb != &rootBlock)
    {
      logicalRight += cb->LogicalLeft();

      krys_debug_assert(currentCache);
      const auto &info = currentCache->GetContainingBlockInfo(*cb);
      cb = info.Block();
      if (!cb)
      {
        break;
      }
      currentCache = info.Cache();
    }
    return logicalRight;
  }

#pragma endregion

#pragma region Fragmentation

  RenderFragmentedFlow *RenderBlock::CachedEnclosingFragmentedFlow() const noexcept
  {
    if (!HasRareData() || !GetRareData().EnclosingFragmentedFlow)
    {
      return nullptr;
    }
    return GetRareData().EnclosingFragmentedFlow->get();
  }

  bool RenderBlock::CachedEnclosingFragmentedFlowNeedsUpdate() const noexcept
  {
    return !HasRareData() || !GetRareData().EnclosingFragmentedFlow;
  }

  void RenderBlock::SetCachedEnclosingFragmentedFlowNeedsUpdate() noexcept
  {
    if (HasRareData())
    {
      EnsureRareData().EnclosingFragmentedFlow = null;
    }
  }

  RenderFragmentedFlow *
    RenderBlock::UpdateCachedEnclosingFragmentedFlow(RenderFragmentedFlow *fragmentedFlow) const noexcept
  {
    // Only a found flow is cached, so blocks outside fragmented flows need no rare data.
    if (!fragmentedFlow)
    {
      return nullptr;
    }
    const_cast<RenderBlock &>(*this).EnsureRareData().EnclosingFragmentedFlow = CreateWeakPtr(fragmentedFlow);
    return fragmentedFlow;
  }

  RenderFragmentedFlow *RenderBlock::LocateEnclosingFragmentedFlow() const noexcept
  {
    if (CachedEnclosingFragmentedFlowNeedsUpdate())
    {
      return UpdateCachedEnclosingFragmentedFlow(RenderBox::LocateEnclosingFragmentedFlow());
    }
    krys_debug_assert(CachedEnclosingFragmentedFlow() == RenderBox::LocateEnclosingFragmentedFlow());
    return CachedEnclosingFragmentedFlow();
  }

  void RenderBlock::ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(
    RenderFragmentedFlow *fragmentedFlow) noexcept
  {
    if (GetFragmentedFlowState() == FragmentedFlowState::NotInsideFlow)
    {
      return;
    }

    if (auto *cachedFragmentedFlow = CachedEnclosingFragmentedFlow())
    {
      fragmentedFlow = cachedFragmentedFlow;
    }
    SetCachedEnclosingFragmentedFlowNeedsUpdate();
    RenderElement::ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(fragmentedFlow);
  }

  LayoutUnit RenderBlock::OffsetFromLogicalTopOfFirstPage() const noexcept
  {
    auto *layoutState = LayoutContext().LayoutState();
    if (layoutState && !layoutState->IsPaginated())
    {
      return 0_lu;
    }

    if (auto *fragmentedFlow = EnclosingFragmentedFlow())
    {
      return fragmentedFlow->OffsetFromLogicalTopOfFirstFragment(this);
    }

    if (layoutState)
    {
      krys_debug_assert(layoutState->Renderer() == this);

      LayoutSize offsetDelta = layoutState->LayoutOffset() - layoutState->PageOffset();
      return IsHorizontalWritingMode() ? offsetDelta.Height() : offsetDelta.Width();
    }

    krys_debug_assert_msg(false, "A block is only paginated during layout or in a fragmented flow.");
    return 0_lu;
  }

  LayoutUnit RenderBlock::PaginationStrut() const noexcept
  {
    return HasRareData() ? GetRareData().PaginationStrut : 0_lu;
  }

  void RenderBlock::SetPaginationStrut(LayoutUnit strut) noexcept
  {
    if (!HasRareData() && !strut)
    {
      return;
    }
    EnsureRareData().PaginationStrut = strut;
  }

  LayoutUnit RenderBlock::PageLogicalOffset() const noexcept
  {
    return HasRareData() ? GetRareData().PageLogicalOffset : 0_lu;
  }

  void RenderBlock::SetPageLogicalOffset(LayoutUnit logicalOffset) noexcept
  {
    if (!HasRareData() && !logicalOffset)
    {
      return;
    }
    EnsureRareData().PageLogicalOffset = logicalOffset;
  }

  void RenderBlock::MarkForPaginationRelayoutIfNeeded() noexcept
  {
    auto *layoutState = LayoutContext().LayoutState();
    if (NeedsLayout() || !layoutState || !layoutState->IsPaginated())
    {
      return;
    }

    if (layoutState->PageLogicalHeightChanged()
        || (layoutState->PageLogicalHeight()
            && layoutState->PageLogicalOffset(this, LogicalTop()) != PageLogicalOffset()))
    {
      SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
    }
  }

  void RenderBlock::PreparePaginationBeforeBlockLayout(RelayoutChildren &relayoutChildren) noexcept
  {
    // Fragments changing widths can force us to relayout our children.
    if (auto *fragmentedFlow = EnclosingFragmentedFlow())
    {
      fragmentedFlow->LogicalWidthChangedInFragmentsForBlock(*this, relayoutChildren);
    }
  }

  RenderFragmentContainer *RenderBlock::FragmentAtBlockOffset(LayoutUnit blockOffset) const noexcept
  {
    if (auto *fragmentedFlow = EnclosingFragmentedFlow();
        fragmentedFlow && fragmentedFlow->HasValidFragmentInfo())
    {
      return fragmentedFlow->FragmentAtBlockOffset(this, OffsetFromLogicalTopOfFirstPage() + blockOffset,
                                                   true);
    }
    return nullptr;
  }

  namespace
  {
    KRYS_NODISCARD bool
      CanComputeFragmentRangeForBox(const RenderBlock &parentBlock, const RenderBox &childBox,
                                    const RenderFragmentedFlow &enclosingFragmentedFlow) noexcept
    {
      if (!enclosingFragmentedFlow.HasFragments())
      {
        return false;
      }
      if (!childBox.CanHaveOutsideFragmentRange())
      {
        return false;
      }
      return enclosingFragmentedFlow.HasCachedFragmentRangeForBox(parentBlock);
    }
  }

  bool RenderBlock::ChildBoxIsUnsplittableForFragmentation(const RenderBox &child) const noexcept
  {
    auto *fragmentedFlow = EnclosingFragmentedFlow();
    bool checkColumnBreaks = fragmentedFlow && fragmentedFlow->ShouldCheckColumnBreaks();
    auto breakInside = child.Style().BreakInside();
    return child.IsUnsplittableForPagination() || breakInside == css::computed::BreakInside::Avoid
           || (checkColumnBreaks && breakInside == css::computed::BreakInside::AvoidColumn);
  }

  void RenderBlock::ComputeFragmentRangeForBoxChild(const RenderBox &box) const noexcept
  {
    auto *fragmentedFlow = EnclosingFragmentedFlow();
    krys_debug_assert(fragmentedFlow && CanComputeFragmentRangeForBox(*this, box, *fragmentedFlow));
    krys_debug_assert(box.GetFragmentedFlowState() == FragmentedFlowState::InsideFlow);

    LayoutUnit offsetFromLogicalTopOfFirstFragment = box.OffsetFromLogicalTopOfFirstPage();
    auto *startFragment =
      fragmentedFlow->FragmentAtBlockOffset(this, offsetFromLogicalTopOfFirstFragment, true);
    auto *endFragment = startFragment;
    if (!ChildBoxIsUnsplittableForFragmentation(box))
    {
      endFragment = fragmentedFlow->FragmentAtBlockOffset(
        this, offsetFromLogicalTopOfFirstFragment + LogicalHeightForChild(box), true);
    }

    fragmentedFlow->SetFragmentRangeForBox(box, startFragment, endFragment);
  }

  void RenderBlock::EstimateFragmentRangeForBoxChild(const RenderBox &box) const noexcept
  {
    auto *fragmentedFlow = EnclosingFragmentedFlow();
    if (!fragmentedFlow || box.GetFragmentedFlowState() == FragmentedFlowState::NotInsideFlow
        || !CanComputeFragmentRangeForBox(*this, box, *fragmentedFlow))
    {
      return;
    }

    if (ChildBoxIsUnsplittableForFragmentation(box))
    {
      ComputeFragmentRangeForBoxChild(box);
      return;
    }

    auto estimatedValues =
      box.ComputeLogicalHeight(RenderFragmentedFlow::MaxLogicalHeight(), LogicalTopForChild(box));
    LayoutUnit offsetFromLogicalTopOfFirstFragment = box.OffsetFromLogicalTopOfFirstPage();
    auto *startFragment =
      fragmentedFlow->FragmentAtBlockOffset(this, offsetFromLogicalTopOfFirstFragment, true);
    auto *endFragment = fragmentedFlow->FragmentAtBlockOffset(
      this, offsetFromLogicalTopOfFirstFragment + estimatedValues.Extent, true);

    fragmentedFlow->SetFragmentRangeForBox(box, startFragment, endFragment);
  }

  bool RenderBlock::UpdateFragmentRangeForBoxChild(const RenderBox &box) const noexcept
  {
    auto *fragmentedFlow = EnclosingFragmentedFlow();
    if (!fragmentedFlow || box.GetFragmentedFlowState() == FragmentedFlowState::NotInsideFlow
        || !CanComputeFragmentRangeForBox(*this, box, *fragmentedFlow))
    {
      return false;
    }

    RenderFragmentContainer *startFragment = nullptr;
    RenderFragmentContainer *endFragment = nullptr;
    fragmentedFlow->GetFragmentRangeForBox(box, startFragment, endFragment);

    ComputeFragmentRangeForBoxChild(box);

    RenderFragmentContainer *newStartFragment = nullptr;
    RenderFragmentContainer *newEndFragment = nullptr;
    fragmentedFlow->GetFragmentRangeForBox(box, newStartFragment, newEndFragment);

    // Changing the start fragment means we shift everything and a relayout is needed.
    if (newStartFragment != startFragment)
    {
      return true;
    }

    // The fragment range of the box has changed. Some boxes (e.g floats) may have been positioned assuming
    // a different range.
    return box.NeedsLayoutAfterFragmentRangeChange() && newEndFragment != endFragment;
  }

#pragma endregion
}
