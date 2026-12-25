/*
 * This file is part of the select element renderer in WebCore.
 *
 * Copyright (C) 2006-2024 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Used/ScrollbarColor.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"

namespace krys::web
{
  class HTMLOptGroupElement;
  class HTMLOptionElement;
  class HTMLSelectElement;

  /// @brief The renderer of a select drawn as a list box: it draws its own items, and is its own scrollable
  /// area, scrolling by pixels, a line at a time being an item.
  class RenderListBox final : public RenderBlockFlow, public ScrollableArea
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderListBox);

  public:
    // Both bases can be pointed to, so each has its own count: a checked pointer to the list box counts as a
    // renderer, and deleting it checks both.
    using CanMakeCheckedPtr<RenderObject, false>::AddRefChecked;
    using CanMakeCheckedPtr<RenderObject, false>::SubRefChecked;

    KRYS_NODISCARD uint32 GetRefCountChecked() const noexcept
    {
      return CanMakeCheckedPtr<RenderObject, false>::GetRefCountChecked()
             + CanMakeCheckedPtr<ScrollableArea, false>::GetRefCountChecked();
    }

    void SetDidBeginCheckedPtrDeletion() noexcept
    {
      CanMakeCheckedPtr<RenderObject, false>::SetDidBeginCheckedPtrDeletion();
      CanMakeCheckedPtr<ScrollableArea, false>::SetDidBeginCheckedPtrDeletion();
    }

  private:
    bool _optionsChanged {true};
    bool _scrollToRevealSelectionAfterLayout {false};
    bool _inAutoscroll {false};
    int32 _optionsLogicalWidth {0};

    RefPtr<Scrollbar> _scrollbar;

  public:
    RenderListBox(HTMLSelectElement &element, css::ComputedStyle &&style) noexcept;

    ~RenderListBox() noexcept override;

    KRYS_NODISCARD HTMLSelectElement &SelectElement() const noexcept;

    void SelectionChanged() noexcept;

    void SetOptionsChanged(bool changed) noexcept
    {
      _optionsChanged = changed;
    }

    KRYS_NODISCARD int32 ListIndexAtOffset(const LayoutSize &offset) const noexcept;

    KRYS_NODISCARD LayoutRect ItemBoundingBoxRect(const LayoutPoint &additionalOffset,
                                                  int32 index) const noexcept;

    KRYS_NODISCARD Maybe<LayoutRect> LocalBoundsOfOption(const HTMLOptionElement &option) const noexcept;

    KRYS_NODISCARD Maybe<LayoutRect>
      LocalBoundsOfOptGroup(const HTMLOptGroupElement &optGroup) const noexcept;

    /// @brief Scrolls the item at @p index fully into the content box, unless it's in view (or will be,
    /// once a smooth scroll ends), smoothly if @p animated.
    /// @return Whether it scrolled.
    bool ScrollToRevealElementAtListIndex(int32 index,
                                          ScrollIsAnimated animated = ScrollIsAnimated::No) noexcept;

    /// @brief Whether the item at @p index is fully in view, in the content box or the padding around it.
    KRYS_NODISCARD bool ListIndexIsVisible(int32 index) const noexcept;

    /// @return The new index, or -1 if no scroll occurred.
    int32 ScrollToward(const PointI &destination) noexcept;

    /// @brief How many items tall the list box is.
    KRYS_NODISCARD uint32 Size() const noexcept;

    bool Scroll(ScrollDirection direction, ScrollGranularity granularity, uint32 stepCount = 1,
                Element **stopElement = nullptr,
                ScrollIsAnimated animated = ScrollIsAnimated::No) noexcept override;

    void ScrollDidEnd() noexcept final;

    KRYS_NODISCARD Scrollbar *VerticalScrollbar() const noexcept final;

    KRYS_NODISCARD Scrollbar *HorizontalScrollbar() const noexcept final;

    /// @brief How far it's scrolled in pixels, as `scrollLeft` and `scrollTop`: along the block axis it's how
    /// far the list is scrolled from its start, negated in a flipped writing mode. Its element keeps it.
    KRYS_NODISCARD ScrollPosition GetScrollPosition() const noexcept final;

    /// @brief Tells its element it's scrolled to @p position, repaints and queues the scroll event.
    /// @note Only what scrolls it calls this: its own SetScrollOffset, or its element's scroller.
    void ScrollTo(const ScrollPosition &position) noexcept;

    KRYS_NODISCARD bool IsRenderListBoxArea() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD bool IsHorizontalWritingMode() const noexcept final
    {
      return RenderBlockFlow::IsHorizontalWritingMode();
    }

  private:
    void WillBeDestroyed() noexcept override;

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderListBox";
    }

    void UpdateFromElement() noexcept override;

    KRYS_NODISCARD bool HasControlClip() const noexcept override
    {
      return true;
    }

    void PaintObject(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept override;

    KRYS_NODISCARD LayoutRect ControlClipRect(const LayoutPoint &additionalOffset) const noexcept override;

    bool IsPointInOverflowControl(HitTestResult &result, const LayoutPoint &locationInContainer,
                                  const LayoutPoint &accumulatedOffset) noexcept override;

    bool LogicalScroll(ScrollLogicalDirection direction, ScrollGranularity granularity, uint32 stepCount = 1,
                       Element **stopElement = nullptr,
                       ScrollIsAnimated animated = ScrollIsAnimated::No) noexcept override;

    void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept override;

    void ComputeIntrinsicLogicalWidths(LayoutUnit &minLogicalWidth,
                                       LayoutUnit &maxLogicalWidth) const noexcept override;

    void ComputePreferredLogicalWidths() noexcept override;

    KRYS_NODISCARD LogicalExtentComputedValues
      ComputeLogicalHeight(LayoutUnit logicalHeight, LayoutUnit logicalTop) const noexcept override;

    void Layout() noexcept override;

    KRYS_NODISCARD bool CanBeProgramaticallyScrolled() const noexcept override
    {
      return true;
    }

    void Autoscroll(const PointI &positionInWindow) noexcept override;

    void PanScroll(const PointI &source, const PointI &mousePosition) noexcept override;

    void StopAutoscroll() noexcept override;

    KRYS_NODISCARD int32 VerticalScrollbarWidth() const noexcept override;

    KRYS_NODISCARD int32 HorizontalScrollbarHeight() const noexcept override;

    KRYS_NODISCARD int32 ScrollLeft() const noexcept override;

    KRYS_NODISCARD int32 ScrollTop() const noexcept override;

    KRYS_NODISCARD int32 ScrollWidth() const noexcept override;

    KRYS_NODISCARD int32 ScrollHeight() const noexcept override;

    void SetScrollLeft(int32 newLeft, const ScrollPositionChangeOptions &options =
                                        ScrollPositionChangeOptions::CreateProgrammatic()) noexcept override;

    void SetScrollTop(int32 newTop, const ScrollPositionChangeOptions &options =
                                      ScrollPositionChangeOptions::CreateProgrammatic()) noexcept override;

    void SetScrollPosition(const ScrollPosition &position,
                           const ScrollPositionChangeOptions &options =
                             ScrollPositionChangeOptions::CreateProgrammatic()) noexcept override;

    KRYS_NODISCARD int32 LogicalScrollTop() const noexcept;

    void SetLogicalScrollTop(int32 newLogicalScrollTop, const ScrollPositionChangeOptions &options) noexcept;

    bool NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                     const HitTestLocation &locationInContainer, const LayoutPoint &accumulatedOffset,
                     HitTestAction hitTestAction) noexcept override;

#pragma region ScrollableArea

    void SetScrollOffset(const ScrollOffset &offset) noexcept final;

    KRYS_NODISCARD ScrollPosition MinimumScrollPosition() const noexcept final;

    KRYS_NODISCARD ScrollPosition MaximumScrollPosition() const noexcept final;

    void InvalidateScrollbar(Scrollbar &scrollbar, const RectI &rect) noexcept final;

    void RegisterForAnimatedScroll() noexcept final;

    // We don't support resize on list boxes yet. If we did these would have to change.
    KRYS_NODISCARD bool IsScrollCornerVisible() const noexcept final
    {
      return false;
    }

    KRYS_NODISCARD RectI ScrollCornerRect() const noexcept final
    {
      return RectI();
    }

    KRYS_NODISCARD PointI ConvertFromContainingViewToScrollbar(
      const Scrollbar &scrollbar, const PointI &parentPoint) const noexcept final;

    KRYS_NODISCARD SizeI ContentsSize() const noexcept final;

    KRYS_NODISCARD SizeI VisibleSize() const noexcept final
    {
      return SizeI(Width().ToInt(), Height().ToInt());
    }

    KRYS_NODISCARD ScrollableArea *EnclosingScrollableArea() const noexcept final;

    KRYS_NODISCARD bool IsScrollableOrRubberbandable() const noexcept final;

    KRYS_NODISCARD bool ShouldPlaceVerticalScrollbarOnLeft() const noexcept final
    {
      return css::computed::ShouldPlaceVerticalScrollbarOnLeft(Style());
    }

    KRYS_NODISCARD bool UseDarkAppearanceForScrollbars() const noexcept final;

    void ScrollbarStyleChanged() noexcept final
    {
      ScrollableArea::ScrollbarStyleChanged();
      // The scrollbar's width is part of the list box's.
      SetNeedsLayoutAndPreferredWidthsUpdate();
    }

    KRYS_NODISCARD ScrollbarWidth ScrollbarWidthStyle() const noexcept final;

    KRYS_NODISCARD Maybe<ScrollbarColor> ScrollbarColorStyle() const noexcept final
    {
      return css::used::ScrollbarColor(Style());
    }

#pragma endregion

    /// @brief Scrolls to @p offset pixels from the list's start, clamped, smoothly if @p options say so.
    void ScrollToLogicalOffset(int32 offset, const ScrollPositionChangeOptions &options =
                                               ScrollPositionChangeOptions::CreateProgrammatic()) noexcept;

    using PaintFunction = Func<void(PaintInfo &, const LayoutPoint &, int32 listItemIndex)>;

    void PaintItem(PaintInfo &paintInfo, const LayoutPoint &paintOffset,
                   const PaintFunction &paintFunction) noexcept;

    void SetHasScrollbar(ScrollbarOrientation orientation) noexcept;

    KRYS_NODISCARD Ref<Scrollbar> CreateScrollbar(ScrollbarOrientation orientation) noexcept;

    void DestroyScrollbar() noexcept;

    KRYS_NODISCARD LayoutUnit ItemLogicalHeight() const noexcept;

    /// @brief How many items fit fully in the content box, at least one.
    KRYS_NODISCARD int32 NumVisibleItems() const noexcept;

    KRYS_NODISCARD int32 NumItems() const noexcept;

    KRYS_NODISCARD LayoutUnit ListLogicalHeight() const noexcept;

    KRYS_NODISCARD Maybe<int32> OptionRowIndex(const HTMLOptionElement &option) const noexcept;

    KRYS_NODISCARD LayoutRect RectForScrollbar(const Scrollbar &scrollbar) const noexcept;

    void PaintScrollbar(PaintInfo &paintInfo, const LayoutPoint &paintOffset, Scrollbar &scrollbar) noexcept;

    void PaintItemForeground(PaintInfo &paintInfo, const LayoutPoint &paintOffset, int32 listIndex) noexcept;

    void PaintItemBackground(PaintInfo &paintInfo, const LayoutPoint &paintOffset, int32 listIndex) noexcept;

    void ScrollToRevealSelection() noexcept;

    KRYS_NODISCARD ScrollbarOrientation ScrollbarOrientationForWritingMode() const noexcept;

    /// @brief How far the list is scrolled from its start, in pixels.
    KRYS_NODISCARD int32 LogicalScrollOffset() const noexcept;

    /// @brief Where the list is scrolling to: the smooth scroll's destination while there is one.
    KRYS_NODISCARD int32 TargetLogicalScrollOffset() const noexcept;

    KRYS_NODISCARD int32 MaximumLogicalScrollOffset() const noexcept;

    /// @brief The index of the first item fully in the content box when scrolled to @p offset.
    KRYS_NODISCARD int32 FirstFullyVisibleIndex(int32 offset) const noexcept;

    /// @brief The index after the last item fully in the content box when scrolled to @p offset.
    KRYS_NODISCARD int32 EndOfFullyVisibleIndexes(int32 offset) const noexcept;

    /// @brief The index of the item, or the gap after it, at @p offset from the list's start.
    KRYS_NODISCARD int32 ItemIndexAtLogicalOffset(LayoutUnit offset) const noexcept;

    KRYS_NODISCARD bool ListIndexIsVisible(int32 index, int32 offset) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderListBox)

  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderListBox();
  }

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
