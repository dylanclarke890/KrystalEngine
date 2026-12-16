/*
 * Copyright (C) 2007, 2013 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/RenderLayoutState.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web
{
  RenderLayoutState::RenderLayoutState(RenderElement &renderer) noexcept
#if KRYS_DEBUG
      : _renderer(&renderer)
#endif
  {
    if (auto *container = renderer.Container())
    {
      PointF absContentPoint = container->LocalToAbsolute(PointF(), {MapCoordinatesMode::UseTransforms});
      _paintOffset = LayoutSize(LayoutUnit(absContentPoint.X()), LayoutUnit(absContentPoint.Y()));

      if (container->HasNonVisibleOverflow())
      {
        _clipped = true;
        auto &containerBox = Downcast<RenderBox>(*container);
        _clipRect = LayoutRect(ToLayoutPoint(_paintOffset), containerBox.CachedSizeForOverflowClip());
        _paintOffset -= ToLayoutSize(LayoutPoint(containerBox.GetScrollPosition()));
      }
    }
    if (_isPaginated)
    {
      // This is just a flag for known page height (see
      // RenderBlockFlow::checkForPaginationLogicalHeightChange).
      _pageLogicalHeight = 1_lu;
    }
  }

  RenderLayoutState::RenderLayoutState(const FrameViewLayoutContext::LayoutStateStack &layoutStateStack,
                                       RenderBox &renderer, const LayoutSize &offset,
                                       LayoutUnit pageLogicalHeight, bool pageLogicalHeightChanged,
                                       Maybe<LineClamp> lineClamp) noexcept
      : _lineClamp(lineClamp)
#if KRYS_DEBUG
        ,
        _renderer(&renderer)
#endif
  {
    if (!layoutStateStack.empty())
    {
      const auto &ancestor = *layoutStateStack.back();
      ComputeOffsets(ancestor, renderer, offset);
      ComputeClipRect(ancestor, renderer);
    }
    ComputePaginationInformation(layoutStateStack, renderer, pageLogicalHeight, pageLogicalHeightChanged);
  }

  void RenderLayoutState::ComputeOffsets(const RenderLayoutState &ancestor, RenderBox &renderer,
                                         LayoutSize offset) noexcept
  {
    bool fixed = renderer.IsFixedPositioned();
    if (fixed)
    {
      PointF fixedOffset = renderer.View().LocalToAbsolute(PointF(), {MapCoordinatesMode::IsFixed});
      _paintOffset = LayoutSize(LayoutUnit(fixedOffset.X()), LayoutUnit(fixedOffset.Y())) + offset;
    }
    else
    {
      _paintOffset = ancestor.PaintOffset() + offset;
    }

    if (renderer.IsOutOfFlowPositioned() && !fixed)
    {
      if (auto *container = DynamicDowncast<RenderInline>(renderer.Container());
          container && container->IsInFlowPositioned())
      {
        _paintOffset += container->OffsetForInFlowPositionedInline(&renderer);
      }
    }

    _layoutOffset = _paintOffset;

    if (renderer.IsInFlowPositioned() && renderer.HasLayer())
    {
      _paintOffset += renderer.Layer()->OffsetForInFlowPosition();
    }

    if (renderer.HasNonVisibleOverflow())
    {
      _paintOffset -= ToLayoutSize(LayoutPoint(renderer.GetScrollPosition()));
    }

    _layoutDelta = ancestor.LayoutDelta();
#if KRYS_DEBUG
    _layoutDeltaXSaturated = ancestor._layoutDeltaXSaturated;
    _layoutDeltaYSaturated = ancestor._layoutDeltaYSaturated;
#endif
  }

  void RenderLayoutState::ComputeClipRect(const RenderLayoutState &ancestor, RenderBox &renderer) noexcept
  {
    _clipped = !renderer.IsFixedPositioned() && ancestor.IsClipped();
    if (_clipped)
    {
      _clipRect = ancestor.ClipRect();
    }
    if (!renderer.HasNonVisibleOverflow())
    {
      return;
    }

    auto paintOffsetForClipRect =
      ToLayoutPoint(_paintOffset + ToLayoutSize(LayoutPoint(renderer.GetScrollPosition())));
    LayoutRect clipRect(paintOffsetForClipRect + renderer.View().FrameView().LayoutContext().LayoutDelta(),
                        renderer.CachedSizeForOverflowClip());
    if (_clipped)
    {
      _clipRect.Intersect(clipRect);
    }
    else
    {
      _clipRect = clipRect;
    }
    _clipped = true;
  }

  void RenderLayoutState::ComputePaginationInformation(
    const FrameViewLayoutContext::LayoutStateStack &layoutStateStack, RenderBox &renderer,
    LayoutUnit pageLogicalHeight, bool pageLogicalHeightChanged) noexcept
  {
    const auto *ancestor = layoutStateStack.empty() ? nullptr : layoutStateStack.back().get();
    // If we establish a new page height, then cache the offset to the top of the first page.
    // We can compare this later on to figure out what part of the page we're actually on.
    if (pageLogicalHeight || renderer.IsRenderFragmentedFlow())
    {
      _pageLogicalHeight = pageLogicalHeight;
      bool isFlipped = renderer.Style().GetWritingMode().IsBlockFlipped();
      _pageOffset = LayoutSize(_layoutOffset.Width()
                                 + (!isFlipped ? renderer.BorderLeft() + renderer.PaddingLeft()
                                               : renderer.BorderRight() + renderer.PaddingRight()),
                               _layoutOffset.Height()
                                 + (!isFlipped ? renderer.BorderTop() + renderer.PaddingTop()
                                               : renderer.BorderBottom() + renderer.PaddingBottom()));
      _pageLogicalHeightChanged = pageLogicalHeightChanged;
      _isPaginated = true;
    }
    else if (ancestor)
    {
      // If we don't establish a new page height, then propagate the old page height and offset down.
      _pageLogicalHeight = ancestor->PageLogicalHeight();
      _pageLogicalHeightChanged = ancestor->PageLogicalHeightChanged();
      _pageOffset = ancestor->PageOffset();

      // Disable pagination for objects we don't support. For now this includes overflow:scroll/auto, inline
      // blocks and writing mode roots.
      if (renderer.IsUnsplittableForPagination())
      {
        _pageLogicalHeight = 0_lu;
        _isPaginated = false;
      }
      else
      {
        _isPaginated = _pageLogicalHeight || renderer.EnclosingFragmentedFlow();
      }
    }
  }

  LayoutUnit RenderLayoutState::PageLogicalOffset(RenderBox *child,
                                                  LayoutUnit childLogicalOffset) const noexcept
  {
    if (child->IsHorizontalWritingMode())
    {
      return _layoutOffset.Height() + childLogicalOffset - _pageOffset.Height();
    }
    return _layoutOffset.Width() + childLogicalOffset - _pageOffset.Width();
  }

  void RenderLayoutState::AddLayoutDelta(LayoutSize delta) noexcept
  {
    _layoutDelta += delta;
#if KRYS_DEBUG
    _layoutDeltaXSaturated |=
      _layoutDelta.Width() == LayoutUnit::Max() || _layoutDelta.Width() == LayoutUnit::Min();
    _layoutDeltaYSaturated |=
      _layoutDelta.Height() == LayoutUnit::Max() || _layoutDelta.Height() == LayoutUnit::Min();
#endif
  }

#if KRYS_DEBUG
  bool RenderLayoutState::LayoutDeltaMatches(LayoutSize delta) const noexcept
  {
    return (delta.Width() == _layoutDelta.Width() || _layoutDeltaXSaturated)
           && (delta.Height() == _layoutDelta.Height() || _layoutDeltaYSaturated);
  }
#endif

  LayoutStateMaintainer::LayoutStateMaintainer(RenderBox &root, LayoutSize offset,
                                               bool disablePaintOffsetCache, LayoutUnit pageHeight,
                                               bool pageHeightChanged) noexcept
      : _context(root.View().FrameView().LayoutContext()),
        _paintOffsetCacheIsDisabled(disablePaintOffsetCache)
  {
    _didPushLayoutState = _context.PushLayoutState(root, offset, pageHeight, pageHeightChanged);
    if (_didPushLayoutState && _paintOffsetCacheIsDisabled)
    {
      _context.DisablePaintOffsetCache();
    }
  }

  LayoutStateMaintainer::~LayoutStateMaintainer() noexcept
  {
    if (!_didPushLayoutState)
    {
      return;
    }
    _context.PopLayoutState();
    if (_paintOffsetCacheIsDisabled)
    {
      _context.EnablePaintOffsetCache();
    }
  }

  LayoutStateDisabler::LayoutStateDisabler(FrameViewLayoutContext &context) noexcept : _context(context)
  {
    _context.DisablePaintOffsetCache();
  }

  LayoutStateDisabler::~LayoutStateDisabler() noexcept
  {
    _context.EnablePaintOffsetCache();
  }

  namespace
  {
    KRYS_NODISCARD bool ShouldDisablePaintOffsetCacheForSubtree(RenderElement &subtreeLayoutRoot) noexcept
    {
      for (auto *renderer = &subtreeLayoutRoot; renderer; renderer = renderer->Container())
      {
        if (renderer->IsTransformed())
        {
          return true;
        }
      }
      return false;
    }
  }

  SubtreeLayoutStateMaintainer::SubtreeLayoutStateMaintainer(RenderElement *subtreeLayoutRoot) noexcept
  {
    if (subtreeLayoutRoot)
    {
      _context = &subtreeLayoutRoot->View().FrameView().LayoutContext();
      _context->PushLayoutState(*subtreeLayoutRoot);
      if (ShouldDisablePaintOffsetCacheForSubtree(*subtreeLayoutRoot))
      {
        _context->DisablePaintOffsetCache();
        _didDisablePaintOffsetCache = true;
      }
    }
  }

  SubtreeLayoutStateMaintainer::~SubtreeLayoutStateMaintainer() noexcept
  {
    if (_context)
    {
      _context->PopLayoutState();
      if (_didDisablePaintOffsetCache)
      {
        _context->EnablePaintOffsetCache();
      }
    }
  }

  FlexPercentResolveDisabler::FlexPercentResolveDisabler(FrameViewLayoutContext &layoutContext,
                                                         const RenderBox &flexItem) noexcept
      : _layoutContext(layoutContext), _flexItem(flexItem)
  {
    _layoutContext.DisablePercentHeightResolveFor(flexItem);
  }

  FlexPercentResolveDisabler::~FlexPercentResolveDisabler() noexcept
  {
    _layoutContext.EnablePercentHeightResolveFor(_flexItem);
  }

  ContentVisibilityOverrideScope::ContentVisibilityOverrideScope(FrameViewLayoutContext &layoutContext,
                                                                 EnumSet<OverrideType> overrideTypes) noexcept
      : _layoutContext(layoutContext)
  {
    if (overrideTypes.contains(OverrideType::Hidden))
    {
      layoutContext.SetIsVisiblityHiddenIgnored(true);
    }
    if (overrideTypes.contains(OverrideType::Auto))
    {
      layoutContext.SetIsVisiblityAutoIgnored(true);
    }
    if (overrideTypes.contains(OverrideType::RevealedWhenFound))
    {
      layoutContext.SetIsRevealedWhenFoundIgnored(true);
    }
  }

  ContentVisibilityOverrideScope::~ContentVisibilityOverrideScope() noexcept
  {
    _layoutContext.SetIsVisiblityHiddenIgnored(false);
    _layoutContext.SetIsVisiblityAutoIgnored(false);
    _layoutContext.SetIsRevealedWhenFoundIgnored(false);
  }
}
