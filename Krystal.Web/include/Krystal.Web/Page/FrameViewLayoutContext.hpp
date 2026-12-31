/*
 * Copyright (C) 2017 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Core/Debug.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Rendering/RenderPtr.hpp"

namespace krys::web
{
  class Document;
  class Frame;
  class FrameView;
  class RenderBlock;
  class RenderBlockFlow;
  class RenderBox;
  class RenderElement;
  class RenderLayoutState;
  class RenderView;

  /// @brief Schedules and runs a view's layout: the style updates layout needs first, then the layout of the
  /// render tree. A scheduled layout runs on the layout timer, when the host next runs the event loop.
  class FrameViewLayoutContext final
  {
    friend class ContentVisibilityOverrideScope;
    friend class LayoutStateMaintainer;
    friend class LayoutStateDisabler;
    friend class SubtreeLayoutStateMaintainer;

    KRYS_NON_COPY_MOVABLE(FrameViewLayoutContext);

  public:
    enum class LayoutPhase : uint8
    {
      OutsideLayout,
      InPreLayout,
      InRenderTreeLayout,
      InViewSizeAdjust,
      InPostLayout,
    };

    /// @brief The `text-box-trim` sides in effect for the block container being laid out: whether the first
    /// formatted line's start is trimmed, and the root of the last formatted line (whose end is trimmed).
    struct TextBoxTrim
    {
      bool TrimFirstFormattedLine {false};
      WeakPtr<const RenderBlockFlow> LastFormattedLineRoot;
    };

    /// @brief The blocks whose scroll info update is delayed until the outermost transaction (a flex
    /// container's layout) commits.
    struct UpdateScrollInfoAfterLayoutTransaction
    {
      int32 NestedCount {0};
      // Keyed by address: a block removes itself when it's destroyed.
      ListHashSet<RenderBlock *> Blocks;
    };

  private:
    enum class LayoutNestedState : uint8
    {
      NotInLayout,
      NotNested,
      Nested,
    };

    /// @brief The renderers the render tree builder detached and destroyed, kept until they're deleted
    /// together, so pointers to them taken during an update stay valid until it ends.
    class DetachedRendererList
    {
    private:
      List<UniquePtr<RenderObject>> _renderers;

    public:
      /// @brief Keeps @p renderer, or destroys it now (returning false) if its render tree is being torn
      /// down.
      bool Append(RenderPtr<RenderObject> renderer) noexcept;

      void Clear() noexcept;
    };

    FrameView &_frameView;
    LayoutPhase _layoutPhase {LayoutPhase::OutsideLayout};
    LayoutNestedState _layoutNestedState {LayoutNestedState::NotInLayout};
    Timer _layoutTimer;
    bool _layoutSchedulingIsEnabled {true};
    bool _firstLayout {true};
    /// @brief Whether the box layout is out of date.
    bool _needsBoxLayout {false};
    WeakPtr<RenderElement> _subtreeLayoutRoot;
    bool _needsFullRepaint {true};
    bool _updateCompositingLayersIsPending {false};
    uint32 _paintOffsetCacheDisableCount {0};
    // Whether layout descends into the content that content-visibility skips, for each reason it's skipped.
    bool _visiblityHiddenIsIgnored {false};
    bool _visiblityAutoIsIgnored {false};
    bool _revealedWhenFoundIgnored {false};
    Maybe<TextBoxTrim> _textBoxTrim;
    Maybe<UpdateScrollInfoAfterLayoutTransaction> _updateScrollInfoAfterLayoutTransaction;
    // Keyed by address: flex layout removes each item it adds.
    HashSet<const RenderBox *> _percentHeightIgnoreList;
    // Keyed by address: a container takes its boxes after its layout, or drops them when it's destroyed.
    HashMap<const RenderBlock *, List<WeakPtr<RenderBox>>> _containersWithDescendantsNeedingTransformUpdate;
    List<AnchorScrollAdjuster> _anchorScrollAdjusters;
    mutable DetachedRendererList _detachedRendererList;

  public:
    explicit FrameViewLayoutContext(FrameView &frameView) noexcept;

    ~FrameViewLayoutContext() noexcept;

    void Layout() noexcept;

    /// @brief Lays out between style updates, so container queries can read their containers' sizes.
    void InterleavedLayout() noexcept;

    bool UpdateCompositingLayersAfterStyleChange() noexcept;

    void UpdateCompositingLayersAfterLayout() noexcept;

    bool UpdateCompositingLayersAfterLayoutIfNeeded() noexcept;

    KRYS_NODISCARD bool NeedsLayout() const noexcept;

    // We rely on the side-effects of layout, like compositing updates, to update state in various subsystems
    // whose dependencies are poorly defined. This call triggers such updates.
    void SetNeedsLayoutAfterViewConfigurationChange() noexcept;

    void ScheduleLayout() noexcept;

    /// @brief Notes that something has changed that the box layout depends on, if that's in use.
    void SetNeedsBoxLayout() noexcept;

    void UnscheduleLayout() noexcept;

    void ScheduleSubtreeLayout(RenderElement &layoutRoot) noexcept;

    void SetNeedsFullRepaint() noexcept
    {
      _needsFullRepaint = true;
    }

    KRYS_NODISCARD bool NeedsFullRepaint() const noexcept
    {
      return _needsFullRepaint;
    }

    KRYS_NODISCARD RenderLayoutState *LayoutState() const noexcept;

    // Returns true if layoutState should be used for its cached offset and clip.
    KRYS_NODISCARD bool IsPaintOffsetCacheEnabled() const noexcept
    {
      return !_paintOffsetCacheDisableCount && LayoutState();
    }
#if KRYS_DEBUG
    void CheckLayoutState() const noexcept;
#endif
    // layoutDelta is used transiently during layout to store how far an object has moved from its
    // last layout location, in order to repaint correctly.
    // If we're doing a full repaint m_layoutState will be 0, but in that case layoutDelta doesn't matter.
    KRYS_NODISCARD LayoutSize LayoutDelta() const noexcept;

    void AddLayoutDelta(const LayoutSize &delta) noexcept;
#if KRYS_DEBUG
    KRYS_NODISCARD bool LayoutDeltaMatches(const LayoutSize &delta) const noexcept;
#endif
    using LayoutStateStack = List<UniquePtr<RenderLayoutState>>;

    void DisablePercentHeightResolveFor(const RenderBox &flexItem) noexcept;

    void EnablePercentHeightResolveFor(const RenderBox &flexItem) noexcept;

    KRYS_NODISCARD bool IsPercentHeightResolveDisabledFor(const RenderBox &flexItem) const noexcept;

    /// @brief Updates @p box's transform after @p container's layout, which its offset path depends on.
    void SetBoxNeedsTransformUpdateAfterContainerLayout(RenderBox &box,
                                                        const RenderBlock &container) noexcept;

    /// @brief The boxes whose transforms update after @p container's layout, which no longer wait for it.
    KRYS_NODISCARD List<WeakPtr<RenderBox>>
      TakeBoxesNeedingTransformUpdateAfterContainerLayout(const RenderBlock &container) noexcept;

    /// @brief Whether layout skips @p renderer, which content-visibility skips, unless layout is forced into
    /// skipped content.
    KRYS_NODISCARD bool IsSkippedContentForLayout(const RenderElement &renderer) const noexcept;

    /// @brief Whether layout skips the contents of @p renderBox, whose contents content-visibility skips,
    /// unless layout is forced into them.
    KRYS_NODISCARD bool IsSkippedContentRootForLayout(const RenderBox &renderBox) const noexcept;

    KRYS_NODISCARD Maybe<TextBoxTrim> GetTextBoxTrim() const noexcept
    {
      return _textBoxTrim;
    }

    void SetTextBoxTrim(Maybe<TextBoxTrim> textBoxTrim) noexcept
    {
      _textBoxTrim = krys::move(textBoxTrim);
    }

    KRYS_NODISCARD UpdateScrollInfoAfterLayoutTransaction &
      GetUpdateScrollInfoAfterLayoutTransaction() noexcept
    {
      if (!_updateScrollInfoAfterLayoutTransaction)
      {
        _updateScrollInfoAfterLayoutTransaction.emplace();
      }
      return *_updateScrollInfoAfterLayoutTransaction;
    }

    KRYS_NODISCARD UpdateScrollInfoAfterLayoutTransaction *
      UpdateScrollInfoAfterLayoutTransactionIfExists() noexcept
    {
      return _updateScrollInfoAfterLayoutTransaction ? &*_updateScrollInfoAfterLayoutTransaction : nullptr;
    }

    /// @brief The renderer the next layout starts from, if it's a subtree layout.
    KRYS_NODISCARD RenderElement *SubtreeLayoutRoot() const noexcept;

    void ClearSubtreeLayoutRoot() noexcept
    {
      _subtreeLayoutRoot = nullptr;
    }

    void ConvertSubtreeLayoutToFullLayout() noexcept;

    KRYS_NODISCARD LayoutPhase GetLayoutPhase() const noexcept
    {
      return _layoutPhase;
    }

    KRYS_NODISCARD bool IsLayoutNested() const noexcept
    {
      return _layoutNestedState == LayoutNestedState::Nested;
    }

    KRYS_NODISCARD bool IsLayoutPending() const noexcept
    {
      return _layoutTimer.IsActive();
    }

    KRYS_NODISCARD bool IsInLayout() const noexcept
    {
      return _layoutPhase != LayoutPhase::OutsideLayout;
    }

    KRYS_NODISCARD bool IsInRenderTreeLayout() const noexcept
    {
      return _layoutPhase == LayoutPhase::InRenderTreeLayout;
    }

    /// @brief Whether the view may paint: not while its render tree is laid out or its size adjusted, nor in
    /// the post-layout tasks.
    /// FIXME: Upstream also paints while running the post-layout tasks asynchronously
    /// (`inAsynchronousTasks`), once they can be.
    KRYS_NODISCARD bool InPaintableState() const noexcept
    {
      return _layoutPhase != LayoutPhase::InRenderTreeLayout && _layoutPhase != LayoutPhase::InViewSizeAdjust
             && _layoutPhase != LayoutPhase::InPostLayout;
    }

    void ResetFirstLayoutFlag() noexcept
    {
      _firstLayout = true;
    }

    KRYS_NODISCARD bool DidFirstLayout() const noexcept
    {
      return !_firstLayout;
    }

    KRYS_NODISCARD FrameView &View() const noexcept
    {
      return _frameView;
    }

    KRYS_NODISCARD web::Frame &Frame() const noexcept;

    KRYS_NODISCARD web::Document *Document() const noexcept;

    KRYS_NODISCARD RenderView *GetRenderView() const noexcept;

    /// @brief Keeps a destroyed renderer until `DeleteDetachedRenderersNow`; returns false if it was deleted
    /// now instead.
    bool AddToDetachedRendererList(RenderPtr<RenderObject> renderer) const noexcept
    {
      return _detachedRendererList.Append(krys::move(renderer));
    }

    void DeleteDetachedRenderersNow() const noexcept
    {
      _detachedRendererList.Clear();
    }

    KRYS_NODISCARD List<AnchorScrollAdjuster> &AnchorScrollAdjusters() noexcept
    {
      return _anchorScrollAdjusters;
    }

    KRYS_NODISCARD const AnchorScrollAdjuster *
      AnchorScrollAdjusterFor(const RenderBox &anchored) const noexcept;

    AnchorScrollAdjuster::Diff RegisterAnchorScrollAdjuster(AnchorScrollAdjuster &&) noexcept;

    void UnregisterAnchorScrollAdjusterFor(const RenderBox &anchored) noexcept;

    void InvalidateAnchorDependenciesForScroller(const RenderBox &scroller) noexcept;

    void RemoveScrollerFromAnchorScrollAdjusters(const RenderBox &scroller) noexcept;

  private:
    void LayoutTimerFired() noexcept;

    // These functions may only be accessed by LayoutStateMaintainer.
    // Subtree push
    void PushLayoutState(RenderElement &root) noexcept;

    bool PushLayoutState(RenderBox &renderer, const LayoutSize &offset, LayoutUnit pageHeight = 0_lu,
                         bool pageHeightChanged = false) noexcept;

    void PopLayoutState() noexcept;

    // Suspends the LayoutState optimization. Used under transforms that cannot be represented by
    // LayoutState (common in SVG) and when manipulating the render tree during layout in ways
    // that can trigger repaint of a non-child (e.g. when a list item moves its list marker around).
    // Note that even when disabled, LayoutState is still used to store layoutDelta.
    // These functions may only be accessed by LayoutStateMaintainer or LayoutStateDisabler.
    KRYS_NODISCARD bool IsVisiblityHiddenIgnored() const noexcept
    {
      return _visiblityHiddenIsIgnored;
    }

    void SetIsVisiblityHiddenIgnored(bool ignored) noexcept
    {
      _visiblityHiddenIsIgnored = ignored;
    }

    KRYS_NODISCARD bool IsVisiblityAutoIgnored() const noexcept
    {
      return _visiblityAutoIsIgnored;
    }

    void SetIsVisiblityAutoIgnored(bool ignored) noexcept
    {
      _visiblityAutoIsIgnored = ignored;
    }

    KRYS_NODISCARD bool IsRevealedWhenFoundIgnored() const noexcept
    {
      return _revealedWhenFoundIgnored;
    }

    void SetIsRevealedWhenFoundIgnored(bool ignored) noexcept
    {
      _revealedWhenFoundIgnored = ignored;
    }

    void DisablePaintOffsetCache() noexcept
    {
      _paintOffsetCacheDisableCount++;
    }

    void EnablePaintOffsetCache() noexcept
    {
      krys_debug_assert(_paintOffsetCacheDisableCount > 0);
      _paintOffsetCacheDisableCount--;
    }

    LayoutStateStack _layoutStateStack;

    KRYS_NODISCARD bool NeedsLayoutInternal() const noexcept;

    void PerformLayout() noexcept;

    KRYS_NODISCARD bool CanPerformLayout() const noexcept;

    KRYS_NODISCARD bool IsLayoutSchedulingEnabled() const noexcept
    {
      return _layoutSchedulingIsEnabled;
    }

    void UpdateStyleForLayout() noexcept;

    void SetSubtreeLayoutRoot(RenderElement &layoutRoot) noexcept;
  };
}
