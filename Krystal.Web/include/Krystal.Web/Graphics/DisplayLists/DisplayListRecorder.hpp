/*
 * Copyright (C) 2016-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"

namespace krys::web
{
  /// @brief A graphics context that records what's drawn into display list items, tracking the transform
  /// and clip bounds as it goes.
  class DisplayListRecorder : public GraphicsContext
  {
    KRYS_NON_COPYABLE(DisplayListRecorder);

  protected:
    /// @brief A level of the state stack: the state, and the transform and clip bounds (in device
    /// coordinates) it draws under.
    struct ContextState
    {
      GraphicsContextState State;
      AffineTransform Transform;
      RectF ClipBounds;
      /// @brief The state the last recorded item drew with, which a state change is recorded against.
      Maybe<GraphicsContextState> LastDrawingState;

      KRYS_NODISCARD ContextState CloneForTransparencyLayer() const noexcept;
    };

  private:
    List<display_list::Item> _items;

    /// @brief What SplitDisplayList gathers what goes on after it in, kept as it's done over and over.
    List<display_list::Item> _openItems;
    /// @brief How many of the items are known not to draw anything.
    size_t _undrawnItems {0};

    SmallList<ContextState, 4> _stateStack;
    RectF _initialClip;

  public:
    DisplayListRecorder(const GraphicsContextState &state, const RectF &initialClip,
                        const AffineTransform &transform) noexcept;

    explicit DisplayListRecorder(SizeF initialClipSize) noexcept
        : DisplayListRecorder({}, {{}, initialClipSize}, {})
    {
    }

    ~DisplayListRecorder() noexcept override;

    /// @brief Starts it again, as a new one with @p initialClip, once what it recorded has been taken and
    /// nothing in it is open.
    void Restart(const RectF &initialClip) noexcept;

    /// @brief What's been recorded so far, read in place; valid until something more is drawn.
    KRYS_NODISCARD Span<const display_list::Item> Items() noexcept KRYS_LIFETIME_BOUND;

    /// @brief What's been recorded, as a display list, leaving the recorder empty.
    KRYS_NODISCARD Ref<const DisplayList> TakeDisplayList() noexcept;

    /// @brief What's been recorded since the last split, as a display list to draw by itself: it undoes the
    /// saves that are open, but not what changes the state outside those. What's recorded next has the same
    /// state, transform and clip, which it starts by setting. No transparency layer may be open.
    /// @return Null if nothing's been drawn since.
    KRYS_NODISCARD RefPtr<const DisplayList> SplitDisplayList() noexcept;

    /// @brief SplitDisplayList for the last of what's recorded, leaving the recorder empty.
    KRYS_NODISCARD RefPtr<const DisplayList> TakeLastOfDisplayList() noexcept;

    /// @brief What's been recorded, leaving the recorder empty.
    KRYS_NODISCARD List<display_list::Item> TakeItems() noexcept;

    /// @brief Records @p displayList's items, rather than a single item drawing it.
    void AppendDisplayList(const DisplayList &displayList) noexcept;

    using GraphicsContext::FillRect;
    using GraphicsContext::Scale;
    using GraphicsContext::Translate;

    void Save(GraphicsContextState::Purpose = GraphicsContextState::Purpose::SaveRestore) noexcept final;

    void Restore(GraphicsContextState::Purpose = GraphicsContextState::Purpose::SaveRestore) noexcept final;

    void Translate(float x, float y) noexcept final;

    void Rotate(float angleInRadians) noexcept final;

    void Scale(const SizeF &) noexcept final;

    void SetTransform(const AffineTransform &) noexcept final;

    void ConcatTransform(const AffineTransform &) noexcept final;

    void ResetClip() noexcept final;

    void Clip(const RectF &) noexcept final;

    void ClipRoundedRect(const RoundedRect &) noexcept final;

    void ClipOut(const RectF &) noexcept final;

    void ClipOut(const Path &) noexcept final;

    void ClipOutRoundedRect(const RoundedRect &) noexcept final;

    void ClipPath(const Path &, WindRule = WindRule::EvenOdd) noexcept final;

    void ClipToImageBuffer(ImageBuffer &, const RectF &) noexcept final;

    void BeginTransparencyLayer(float) noexcept final;

    void BeginTransparencyLayer(CompositeOperator, krys::BlendMode = BlendMode::Normal) noexcept final;

    void EndTransparencyLayer() noexcept final;

    void DrawRect(const RectF &, float = 1) noexcept final;

    void DrawLine(const PointF &point1, const PointF &point2) noexcept final;

    void DrawLinesForText(const PointF &, float thickness, Span<const SegmentF>, bool isPrinting,
                          bool doubleLines, web::LineStyle) noexcept final;

    void DrawDotsForDocumentMarker(const RectF &, DocumentMarkerLineStyle) noexcept final;

    void DrawEllipse(const RectF &) noexcept final;

    void DrawPath(const Path &) noexcept final;

    void DrawFocusRing(const Path &, float outlineWidth, const Colour &) noexcept final;

    void DrawFocusRing(const List<RectF> &, float outlineOffset, float outlineWidth,
                       const Colour &) noexcept final;

    void FillEllipse(const RectF &) noexcept final;

    void FillPath(const Path &) noexcept final;

    void FillRect(const RectF &, RequiresClipToRect = RequiresClipToRect::Yes) noexcept final;

    void FillRect(const RectF &, const Colour &) noexcept final;

    void FillRect(const RectF &, Gradient &) noexcept final;

    void FillRect(const RectF &, Gradient &, const AffineTransform &,
                  RequiresClipToRect = RequiresClipToRect::Yes) noexcept final;

    void FillRect(const RectF &, const Colour &, CompositeOperator,
                  krys::BlendMode = BlendMode::Normal) noexcept final;

    void FillRoundedRect(const RoundedRect &, const Colour &,
                         krys::BlendMode = BlendMode::Normal) noexcept final;

    void FillRectWithRoundedHole(const RectF &, const RoundedRect &, const Colour &) noexcept final;

    void DrawGlyphs(const Font &, Span<const text::Glyph>, Span<const SizeF>,
                    const PointF &localAnchor) noexcept final;

    void DrawGlyphRun(const GlyphRun &glyphs, const PointF &point) noexcept final;

    void DrawDisplayList(const DisplayList &) noexcept final;

    void DrawControlPart(ControlPart &, const RoundedRect &borderRect, float deviceScaleFactor,
                         const ControlStyle &) noexcept final;

    void DrawNativeImage(NativeImage &, const RectF &destRect, const RectF &srcRect,
                         ImagePaintingOptions) noexcept final;

    void DrawPattern(NativeImage &, const RectF &destRect, const RectF &tileRect, const AffineTransform &,
                     const PointF &phase, const SizeF &spacing, ImagePaintingOptions) noexcept final;

    void DrawFilteredImageBuffer(ImageBuffer *sourceImage, const RectF &sourceImageRect,
                                 const ResolvedFilter &) noexcept final;

    /// @note Not final: an accelerated buffer's recorder draws a copy of an accelerated source.
    void DrawImageBuffer(ImageBuffer &, const RectF &destRect, const RectF &srcRect,
                         ImagePaintingOptions) noexcept override;

    void DrawPattern(ImageBuffer &, const RectF &destRect, const RectF &tileRect, const AffineTransform &,
                     const PointF &phase, const SizeF &spacing, ImagePaintingOptions) noexcept final;

    void StrokeRect(const RectF &, float) noexcept final;

    void StrokeEllipse(const RectF &) noexcept final;

    void StrokePath(const Path &) noexcept final;

    void ClearRect(const RectF &) noexcept final;

    void ApplyDeviceScaleFactor(float) noexcept final;

  protected:
    KRYS_NODISCARD const SmallList<ContextState, 4> &StateStack() const noexcept
    {
      return _stateStack;
    }

  private:
    void FillRoundedRectImpl(const RoundedRect &, const Colour &) noexcept final
    {
      krys_debug_assert(false);
    }

    KRYS_NODISCARD const GraphicsContextState &State() const noexcept final;

    void DidUpdateState(GraphicsContextState &) noexcept final;

    void DidUpdateSingleState(GraphicsContextState &, GraphicsContextState::ChangeIndex) noexcept final;

    KRYS_NODISCARD AffineTransform GetTransform() const noexcept final;

    KRYS_NODISCARD RectI ClipBounds() const noexcept final;

    KRYS_NODISCARD const ContextState &CurrentState() const noexcept;

    KRYS_NODISCARD ContextState &CurrentState() noexcept;

    /// @brief The initial clip, in the current coordinates.
    KRYS_NODISCARD RectF InitialClip() const noexcept;

    /// @brief Records the state's changes since the last drawing, as inline colours where they're only
    /// those, before something that draws with it.
    void AppendStateChangeItemIfNecessary() noexcept;

    /// @brief Records @p item, drawn with the current state.
    template <typename TItem>
    void AppendDrawingItem(TItem &&item) noexcept
    {
      AppendStateChangeItemIfNecessary();
      _items.emplace_back(std::forward<TItem>(item));
    }

    /// @brief Records the state's changes, then pushes a state level for a save or a transparency layer.
    void PushState(GraphicsContextState::Purpose purpose) noexcept;

    /// @brief Narrows the clip bounds to @p rect, in the current coordinates, after recording the state's
    /// changes (a clip may use some, such as antialiasing).
    void ClipBoundsTo(const RectF &rect) noexcept;
  };
}
