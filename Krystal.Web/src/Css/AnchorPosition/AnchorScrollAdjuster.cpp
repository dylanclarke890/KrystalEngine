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

#include "Krystal.Web/Css/AnchorPosition/AnchorScrollAdjuster.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/Css/AnchorPosition/PositionVisibilityChecks.hpp"
#include "Krystal.Web/Css/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Display/Used/Visibility.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Resolution/StyleScope.hpp"
#include "Krystal.Web/Css/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Html/Interaction/PopoverData.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/Fragmentation/RenderFragmentedFlow.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/PositionedLayoutConstraints.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web
{
  AnchorScrollSnapshot::AnchorScrollSnapshot(const RenderBox &scroller, LayoutPoint snapshot) noexcept
      : Scroller(CreateWeakPtr(&scroller)), ScrollSnapshot(snapshot)
  {
  }

  AnchorScrollSnapshot::AnchorScrollSnapshot(LayoutPoint snapshot) noexcept : ScrollSnapshot(snapshot)
  {
  }

  LayoutSize AnchorScrollSnapshot::AdjustmentForCurrentScrollPosition() const noexcept
  {
    if (Scroller)
    {
      return ScrollSnapshot - LayoutPoint(Scroller->GetScrollPosition());
    }
    return {};
  }

  bool AnchorScrollSnapshot::operator==(const AnchorScrollSnapshot &other) const noexcept
  {
    return Scroller.get() == other.Scroller.get() && ScrollSnapshot == other.ScrollSnapshot;
  }

  bool AnchorScrollAdjuster::IsEmpty() const noexcept
  {
    return _scrollSnapshots.empty() && !(_hasChainedAnchor || _hasStickyAnchor);
  }

  AnchorScrollAdjuster::AnchorScrollAdjuster(RenderBox &anchored,
                                             const RenderBoxModelObject &defaultAnchor) noexcept
      : _anchored(ShareCheckedRef(anchored))
  {
    const auto &style = anchored.Style();

    auto compensatedAxes = style.AnchorFunctionScrollCompensatedAxes();
    _needsXAdjustment = compensatedAxes.contains(BoxAxis::Horizontal);
    _needsYAdjustment = compensatedAxes.contains(BoxAxis::Vertical);

    auto containingWritingMode = anchored.Container()->Style().GetWritingMode();
    if (auto positionAreaValue = style.PositionArea().TryValue())
    {
      auto positionArea = css::ToUsed<css::used::PositionArea>(
        *positionAreaValue, css::used::PositionAreaContext {containingWritingMode, style.GetWritingMode()});
      if (positionArea.Track(BoxAxis::Horizontal) != css::computed::PositionAreaTrack::SpanAll)
      {
        _needsXAdjustment = true;
      }
      else
      {
        if (containingWritingMode.IsHorizontal())
        {
          auto alignment = style.JustifySelf();
          _needsXAdjustment |= alignment.IsAuto() || alignment.IsNormal() || alignment.IsAnchorCenter();
        }
        else
        {
          auto alignment = style.AlignSelf();
          _needsXAdjustment |= alignment.IsAuto() || alignment.IsNormal() || alignment.IsAnchorCenter();
        }
      }
      if (positionArea.Track(BoxAxis::Vertical) != css::computed::PositionAreaTrack::SpanAll)
      {
        _needsYAdjustment = true;
      }
      else
      {
        if (containingWritingMode.IsHorizontal())
        {
          auto alignment = style.AlignSelf();
          _needsYAdjustment |= alignment.IsAuto() || alignment.IsNormal() || alignment.IsAnchorCenter();
        }
        else
        {
          auto alignment = style.JustifySelf();
          _needsYAdjustment |= alignment.IsAuto() || alignment.IsNormal() || alignment.IsAnchorCenter();
        }
      }
    }

    if (!_needsXAdjustment)
    {
      _needsXAdjustment = containingWritingMode.IsHorizontal() ? style.JustifySelf().IsAnchorCenter()
                                                               : style.AlignSelf().IsAnchorCenter();
    }
    if (!_needsYAdjustment)
    {
      // Upstream reads align-self in both branches.
      _needsYAdjustment = containingWritingMode.IsHorizontal() ? style.AlignSelf().IsAnchorCenter()
                                                               : style.JustifySelf().IsAnchorCenter();
    }

    _isHidden = style.IsForceHidden();

    _hasStickyAnchor = defaultAnchor.IsStickilyPositioned();
    if (_hasStickyAnchor)
    {
      _stickySnapshot = defaultAnchor.StickyPositionOffset();
    }

    if (const auto *anchorBox = DynamicDowncast<RenderBox>(defaultAnchor))
    {
      if (css::DefaultAnchorForBox(*anchorBox))
      {
        _hasChainedAnchor = true;
      }
    }
  }

  AnchorScrollAdjuster::AnchorScrollAdjuster(const AnchorScrollAdjuster &) noexcept = default;

  AnchorScrollAdjuster::AnchorScrollAdjuster(AnchorScrollAdjuster &&) noexcept = default;

  AnchorScrollAdjuster::~AnchorScrollAdjuster() noexcept = default;

  AnchorScrollAdjuster &AnchorScrollAdjuster::operator=(const AnchorScrollAdjuster &) noexcept = default;

  AnchorScrollAdjuster &AnchorScrollAdjuster::operator=(AnchorScrollAdjuster &&) noexcept = default;

  RenderBox *AnchorScrollAdjuster::Anchored() const noexcept
  {
    return _anchored.get();
  }

  bool AnchorScrollAdjuster::RecaptureDiffers(const AnchorScrollAdjuster &other) const noexcept
  {
    bool same = _anchored.get() == other._anchored.get() && _scrollSnapshots == other._scrollSnapshots
                && _stickySnapshot == other._stickySnapshot;
    return !same;
  }

  void AnchorScrollAdjuster::AddSnapshot(const RenderBox &scroller) noexcept
  {
    krys_debug_assert(scroller.HasPotentiallyScrollableOverflow() && !scroller.IsRenderView());
    _scrollSnapshots.emplace_back(scroller, LayoutPoint(scroller.ConstrainedScrollPosition()));
  }

  static ScrollPosition ConstrainedViewportScrollPosition(const FrameView &view) noexcept
  {
    auto position = view.ScrollPositionRespectingCustomFixedPosition();
    return view.ConstrainedScrollPosition(ScrollPosition {position.X().ToInt(), position.Y().ToInt()});
  }

  void AnchorScrollAdjuster::AddViewportSnapshot(const RenderView &renderView) noexcept
  {
    auto position = ConstrainedViewportScrollPosition(renderView.FrameView());
    _scrollSnapshots.insert(_scrollSnapshots.begin(), AnchorScrollSnapshot {LayoutPoint(position)});
    _adjustForViewport = true;
  }

  LayoutSize AnchorScrollAdjuster::AdjustmentForViewport(const RenderView &renderView) const noexcept
  {
    if (_adjustForViewport)
    {
      // Viewport snapshot is stored in the first slot.
      krys_debug_assert(!_scrollSnapshots.empty() && !_scrollSnapshots.front().Scroller);
      return _scrollSnapshots.front().ScrollSnapshot
             - LayoutPoint(ConstrainedViewportScrollPosition(renderView.FrameView()));
    }
    return {};
  }

  LayoutSize AnchorScrollAdjuster::AccumulateAdjustments(const RenderView &renderView,
                                                         const RenderBox &anchored) const noexcept
  {
    krys_debug_assert(_anchored.get() == &anchored);
    LayoutSize scrollAdjustment;

    if (_hasChainedAnchor || _hasStickyAnchor)
    {
      if (auto *defaultAnchor = css::DefaultAnchorForBox(anchored))
      {
        const auto *defaultAnchorBox = DynamicDowncast<RenderBox>(defaultAnchor);
        krys_debug_assert(defaultAnchorBox); // We shouldn't exist if there's no default anchor.
        if (defaultAnchorBox)
        {
          // The anchor may itself be scroll-compensated. Recurse if needed.
          if (const auto *chainedAdjuster =
                renderView.FrameView().LayoutContext().AnchorScrollAdjusterFor(*defaultAnchorBox))
          {
            scrollAdjustment += chainedAdjuster->AccumulateAdjustments(renderView, *defaultAnchorBox);
          }
          // Compensate for sticky adjustments.
          if (_hasStickyAnchor)
          {
            scrollAdjustment += defaultAnchorBox->StickyPositionOffset() - _stickySnapshot;
          }
        }
      }
    }

    for (const auto &snapshot : _scrollSnapshots)
    {
      scrollAdjustment += snapshot.AdjustmentForCurrentScrollPosition();
    }
    scrollAdjustment += AdjustmentForViewport(renderView);

    if (!_needsXAdjustment)
    {
      scrollAdjustment.SetWidth(0_lu);
    }
    if (!_needsYAdjustment)
    {
      scrollAdjustment.SetHeight(0_lu);
    }
    return scrollAdjustment;
  }

  void AnchorScrollAdjuster::SetFallbackLimits(const RenderBox &anchored) noexcept
  {
    auto xConstraints = PositionedLayoutConstraints {
      anchored, anchored.GetWritingMode().IsHorizontal() ? LogicalBoxAxis::Inline : LogicalBoxAxis::Block};
    auto yConstraints = PositionedLayoutConstraints {
      anchored, anchored.GetWritingMode().IsHorizontal() ? LogicalBoxAxis::Block : LogicalBoxAxis::Inline};
    auto xLimits = xConstraints.OriginalContainingRange();
    auto yLimits = yConstraints.OriginalContainingRange();

    auto marginRect = anchored.MarginBoxRect();
    marginRect.MoveBy(anchored.Location());
    _fallbackLimits.Min.SetWidth(xLimits.Min() - marginRect.X());
    _fallbackLimits.Min.SetHeight(yLimits.Min() - marginRect.Y());
    _fallbackLimits.Max.SetWidth(xLimits.Max() - marginRect.MaxX());
    _fallbackLimits.Max.SetHeight(yLimits.Max() - marginRect.MaxY());

    _hasFallback = true;
  }

  bool AnchorScrollAdjuster::InvalidateForScroller(const RenderBox &scroller) noexcept
  {
    bool anchoredNeedsInvalidation = false;
    for (const auto &snapshot : _scrollSnapshots)
    {
      if (snapshot.Scroller.get() == &scroller)
      {
        anchoredNeedsInvalidation = true;
        break;
      }
    }
    if (anchoredNeedsInvalidation)
    {
      _anchored->SetNeedsLayout();
      krys_debug_assert(_anchored->GetElement());
      if (auto *element = _anchored->GetElement())
      {
        element->InvalidateForAnchorRectChange();
      }
    }
    return anchoredNeedsInvalidation;
  }
}

namespace krys::web::css
{
  static inline void ClearAnchorScrollSnapshots(RenderBox &anchored) noexcept
  {
    if (!anchored.Layer()->AnchorScrollAdjustment())
    {
      return;
    }
    anchored.View().FrameView().LayoutContext().UnregisterAnchorScrollAdjusterFor(anchored);
  }

  void CaptureScrollSnapshots(RenderBox &anchored, bool invalidateStyleForScrollPositionChanges) noexcept
  {
    if (!anchored.Layer())
    {
      return;
    }

    auto *defaultAnchor = DefaultAnchorForBox(anchored);
    if (!defaultAnchor)
    {
      return ClearAnchorScrollSnapshots(anchored);
    }

    AnchorScrollAdjuster adjuster(anchored, *defaultAnchor);
    // Note: We sometimes hit this path during interleaved layout because style bits aren't set yet.
    if (!adjuster.MayNeedAdjustment())
    {
      return ClearAnchorScrollSnapshots(anchored);
    }

    auto *containingBlock = anchored.ContainingBlock();
    krys_debug_assert(defaultAnchor->IsDescendantOf(containingBlock));

    bool isFixedAnchor = defaultAnchor->Layer() && defaultAnchor->Layer()->BehavesAsFixed();
    for (auto *ancestor = defaultAnchor->Container(); ancestor && ancestor != containingBlock;
         ancestor = ancestor->Container())
    {
      if (auto *box = DynamicDowncast<RenderBox>(ancestor))
      {
        if (box->HasPotentiallyScrollableOverflow())
        {
          adjuster.AddSnapshot(*box);
        }
        if (box->Layer() && box->Layer()->BehavesAsFixed())
        {
          isFixedAnchor = true;
        }
      }
    }

    if (anchored.Layer() && anchored.Layer()->BehavesAsFixed() && !isFixedAnchor)
    {
      adjuster.AddViewportSnapshot(anchored.View());
    }

    if (adjuster.IsEmpty())
    {
      return ClearAnchorScrollSnapshots(anchored);
    }

    if (!anchored.Style().PositionTryFallbacks().IsNone()
        || anchored.Style().PositionVisibility().contains(computed::PositionVisibilityValue::NoOverflow))
    {
      adjuster.SetFallbackLimits(anchored);
    }

    auto captureDiff =
      anchored.View().FrameView().LayoutContext().RegisterAnchorScrollAdjuster(krys::move(adjuster));
    if (invalidateStyleForScrollPositionChanges && AnchorScrollAdjuster::Diff::SnapshotsDiffer == captureDiff
        && anchored.Style().UsesAnchorFunctions())
    {
      // Scroll positions changed since the last capture, which means anchor() resolution needs updating.
      if (auto *element = anchored.GetElement())
      {
        element->InvalidateForAnchorRectChange();
      }
    }
    (void)anchored.Layer()->SetAnchorScrollAdjustment({});
  }

  void UpdateScrollAdjustments(RenderView &renderView) noexcept
  {
    // https://drafts.csswg.org/css-anchor-position-1/#scroll
    auto &layoutContext = renderView.FrameView().LayoutContext();
    bool needsRecompositing = false;

    for (const auto &adjuster : layoutContext.AnchorScrollAdjusters())
    {
      auto *anchored = adjuster.Anchored();
      if (!anchored || !anchored->Layer())
      {
        krys_debug_assert(false); // RenderBox failed to clean up.
        continue;
      }

      LayoutSize scrollOffset = adjuster.AccumulateAdjustments(renderView, *anchored);
      if (!anchored->Layer()->SetAnchorScrollAdjustment(scrollOffset))
      {
        continue;
      }

      bool shouldBeHidden = false;
      bool needsInvalidation = false;
      if (adjuster.HasFallbackLimits())
      {
        if (adjuster.ExceedsFallbackLimits(scrollOffset))
        {
          if (!anchored->Style().PositionTryFallbacks().IsNone())
          {
            anchored->SetNeedsLayout();
            needsInvalidation = true;
          }
          else
          {
            shouldBeHidden =
              anchored->Style().PositionVisibility().contains(computed::PositionVisibilityValue::NoOverflow);
          }
        }
      }
      if (!shouldBeHidden
          && anchored->Style().PositionVisibility().contains(
            computed::PositionVisibilityValue::AnchorsVisible))
      {
        shouldBeHidden = IsDefaultAnchorInvisibleOrClippedByInterveningBoxes(*anchored);
      }

      if (needsInvalidation || shouldBeHidden != adjuster.IsHidden())
      {
        krys_debug_assert(anchored->GetElement());
        if (auto *element = anchored->GetElement())
        {
          element->InvalidateForAnchorRectChange(); // FIXME: Optimize this.
        }
      }
      else
      {
        needsRecompositing = true;
      }
    }

    if (needsRecompositing && !layoutContext.IsInLayout())
    {
      renderView.Compositor().ScheduleCompositingLayerUpdate();
    }
  }
}
