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

#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Graphics/Filters/ResolvedFilter.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

namespace krys::web
{
  namespace dl = display_list;

  auto DisplayListRecorder::ContextState::CloneForTransparencyLayer() const noexcept -> ContextState
  {
    Maybe<GraphicsContextState> lastDrawingState;
    if (LastDrawingState)
    {
      lastDrawingState = LastDrawingState->Clone(GraphicsContextState::Purpose::TransparencyLayer);
    }
    return {State.Clone(GraphicsContextState::Purpose::TransparencyLayer), Transform, ClipBounds,
            krys::move(lastDrawingState)};
  }

  DisplayListRecorder::DisplayListRecorder(const GraphicsContextState &state, const RectF &initialClip,
                                           const AffineTransform &initialTransform) noexcept
      : GraphicsContext(state), _initialClip(initialTransform.MapRect(initialClip))
  {
    krys_debug_assert(state.Changes().empty());
    _stateStack.push_back({state, initialTransform, _initialClip});
  }

  DisplayListRecorder::~DisplayListRecorder() noexcept
  {
    krys_debug_assert(_stateStack.size() == 1); // If this fires, a save or transparency layer wasn't ended.
  }

  void DisplayListRecorder::Restart(const RectF &initialClip) noexcept
  {
    krys_debug_assert(_stateStack.size() == 1);
    _state = {};
    _initialClip = initialClip;
    _stateStack.back() = {_state, {}, _initialClip};
    _items.clear();
    _undrawnItems = 0;
  }

  Span<const display_list::Item> DisplayListRecorder::Items() noexcept
  {
    AppendStateChangeItemIfNecessary();
    return _items;
  }

  Ref<const DisplayList> DisplayListRecorder::TakeDisplayList() noexcept
  {
    return DisplayList::Create(TakeItems());
  }

  namespace
  {
    template <typename... TItems>
    KRYS_NODISCARD bool IsAnyOf(const display_list::Item &item) noexcept
    {
      return (std::holds_alternative<TItems>(item) || ...);
    }

    /// @brief Whether @p item only saves, restores or changes the state.
    KRYS_NODISCARD bool OnlyChangesState(const display_list::Item &item) noexcept
    {
      return IsAnyOf<dl::ApplyDeviceScaleFactor, dl::Clip, dl::ClipRoundedRect, dl::ClipOut,
                     dl::ClipOutRoundedRect, dl::ClipOutToPath, dl::ClipPath, dl::ClipToImageBuffer,
                     dl::ConcatenateTransform, dl::ResetClip, dl::Rotate, dl::Scale, dl::SetTransform,
                     dl::SetInlineFillColor, dl::SetInlineStroke, dl::SetState, dl::Translate>(item);
    }

    KRYS_NODISCARD bool DrawsAnything(const display_list::Item &item) noexcept
    {
      return !OnlyChangesState(item) && !IsAnyOf<dl::Save, dl::Restore>(item);
    }

    /// @brief Gives @p open the items of @p items that what's drawn after them is still drawn under: the
    /// saves that aren't undone, and what changes the state in or outside those. @p openSaves is given how
    /// many there are, and @p draws whether any draw anything.
    void FindOpenStateItems(Span<const display_list::Item> items, List<display_list::Item> &open,
                            size_t &openSaves, bool &draws) noexcept
    {
      open.clear();
      SmallList<size_t, 16> saves;
      size_t transparencyLayers = 0;
      for (const auto &item : items)
      {
        // What's in a transparency layer goes with it.
        if (IsAnyOf<dl::BeginTransparencyLayer, dl::BeginTransparencyLayerWithCompositeMode>(item))
        {
          ++transparencyLayers;
          draws = true;
          continue;
        }
        if (IsAnyOf<dl::EndTransparencyLayer>(item))
        {
          --transparencyLayers;
          continue;
        }
        if (transparencyLayers)
        {
          continue;
        }
        if (IsAnyOf<dl::Save>(item))
        {
          saves.push_back(open.size());
          open.push_back(item);
          continue;
        }
        if (IsAnyOf<dl::Restore>(item))
        {
          while (open.size() > saves.back())
          {
            open.pop_back();
          }
          saves.pop_back();
          continue;
        }
        if (OnlyChangesState(item))
        {
          open.push_back(item);
        }
        else
        {
          draws = true;
        }
      }
      krys_debug_assert(!transparencyLayers);
      openSaves = saves.size();
    }
  }

  RefPtr<const DisplayList> DisplayListRecorder::TakeLastOfDisplayList() noexcept
  {
    const auto saves =
      std::ranges::count_if(_items, [](const auto &item) { return IsAnyOf<dl::Save>(item); });
    const auto restores =
      std::ranges::count_if(_items, [](const auto &item) { return IsAnyOf<dl::Restore>(item); });
    if (saves != restores)
    {
      return SplitDisplayList();
    }
    const auto draws =
      std::ranges::any_of(Span<const display_list::Item>(_items).subspan(_undrawnItems), DrawsAnything);
    auto items = TakeItems();
    if (!draws)
    {
      return nullptr;
    }
    return DisplayList::Create(krys::move(items));
  }

  RefPtr<const DisplayList> DisplayListRecorder::SplitDisplayList() noexcept
  {
    AppendStateChangeItemIfNecessary();
    if (std::ranges::none_of(Span<const display_list::Item>(_items).subspan(_undrawnItems), DrawsAnything))
    {
      _undrawnItems = _items.size();
      return nullptr;
    }
    size_t openSaves = 0;
    auto draws = false;
    FindOpenStateItems(_items, _openItems, openSaves, draws);
    krys_debug_assert(draws);
    List<display_list::Item> drawn;
    drawn.reserve(_items.size() + openSaves);
    std::ranges::move(_items, std::back_inserter(drawn));
    for (size_t index = 0; index < openSaves; ++index)
    {
      drawn.emplace_back(dl::Restore());
    }
    _items.swap(_openItems);
    _undrawnItems = _items.size();
    return DisplayList::Create(krys::move(drawn));
  }

  List<display_list::Item> DisplayListRecorder::TakeItems() noexcept
  {
    AppendStateChangeItemIfNecessary();
    _items.shrink_to_fit();
    _undrawnItems = 0;
    return krys::move(_items);
  }

  void DisplayListRecorder::AppendDisplayList(const DisplayList &displayList) noexcept
  {
    GraphicsContext::DrawDisplayList(displayList);
  }

  const GraphicsContextState &DisplayListRecorder::State() const noexcept
  {
    return CurrentState().State;
  }

  void DisplayListRecorder::DidUpdateState(GraphicsContextState &state) noexcept
  {
    CurrentState().State.MergeLastChanges(state, CurrentState().LastDrawingState);
    state.DidApplyChanges();
  }

  void DisplayListRecorder::DidUpdateSingleState(GraphicsContextState &state,
                                                 GraphicsContextState::ChangeIndex changeIndex) noexcept
  {
    krys_debug_assert(
      [&]
      {
        auto changes = state.Changes();
        changes.Remove(changeIndex.ToChange());
        return changes.empty();
      }());
    CurrentState().State.MergeSingleChange(state, changeIndex, CurrentState().LastDrawingState);
    state.DidApplyChanges();
  }

  AffineTransform DisplayListRecorder::GetTransform() const noexcept
  {
    return CurrentState().Transform;
  }

  RectI DisplayListRecorder::ClipBounds() const noexcept
  {
    // With a transform that can't be inverted, the bounds are as they are, as Core Graphics does.
    if (auto inverse = CurrentState().Transform.Inverse())
    {
      return EnclosingRectI(inverse->MapRect(CurrentState().ClipBounds));
    }
    return EnclosingRectI(CurrentState().ClipBounds);
  }

  const DisplayListRecorder::ContextState &DisplayListRecorder::CurrentState() const noexcept
  {
    krys_debug_assert(!_stateStack.empty());
    return _stateStack.back();
  }

  DisplayListRecorder::ContextState &DisplayListRecorder::CurrentState() noexcept
  {
    krys_debug_assert(!_stateStack.empty());
    return _stateStack.back();
  }

  RectF DisplayListRecorder::InitialClip() const noexcept
  {
    if (auto inverse = CurrentState().Transform.Inverse())
    {
      return inverse->MapRect(_initialClip);
    }
    return _initialClip;
  }

  void DisplayListRecorder::PushState(GraphicsContextState::Purpose purpose) noexcept
  {
    AppendStateChangeItemIfNecessary();
    GraphicsContext::Save(purpose);
    _stateStack.push_back(purpose == GraphicsContextState::Purpose::TransparencyLayer
                            ? _stateStack.back().CloneForTransparencyLayer()
                            : _stateStack.back());
  }

  void DisplayListRecorder::ClipBoundsTo(const RectF &rect) noexcept
  {
    AppendStateChangeItemIfNecessary();
    CurrentState().ClipBounds.Intersect(CurrentState().Transform.MapRect(rect));
  }

  void DisplayListRecorder::Save(GraphicsContextState::Purpose purpose) noexcept
  {
    krys_debug_assert(purpose == GraphicsContextState::Purpose::SaveRestore);
    PushState(purpose);
    _items.emplace_back(dl::Save());
  }

  void DisplayListRecorder::Restore(GraphicsContextState::Purpose purpose) noexcept
  {
    if (_stateStack.size() <= 1)
    {
      return;
    }
    krys_debug_assert(purpose == GraphicsContextState::Purpose::SaveRestore);
    AppendStateChangeItemIfNecessary();
    GraphicsContext::Restore(purpose);
    _stateStack.pop_back();
    _items.emplace_back(dl::Restore());
  }

  void DisplayListRecorder::Translate(float x, float y) noexcept
  {
    if (!x && !y)
    {
      return;
    }
    CurrentState().Transform.Translate(x, y);
    _items.emplace_back(dl::Translate(x, y));
  }

  void DisplayListRecorder::Rotate(float angleInRadians) noexcept
  {
    if (AreEssentiallyEqual(0.f, std::fmodf(angleInRadians, std::numbers::pi_v<float> * 2.f)))
    {
      return;
    }
    CurrentState().Transform.Rotate(rad2deg(static_cast<double>(angleInRadians)));
    _items.emplace_back(dl::Rotate(angleInRadians));
  }

  void DisplayListRecorder::Scale(const SizeF &scale) noexcept
  {
    if (AreEssentiallyEqual(scale, SizeF {1.f, 1.f}))
    {
      return;
    }
    CurrentState().Transform.Scale(scale);
    _items.emplace_back(dl::Scale(scale));
  }

  void DisplayListRecorder::SetTransform(const AffineTransform &transform) noexcept
  {
    CurrentState().Transform = transform;
    _items.emplace_back(dl::SetTransform(transform));
  }

  void DisplayListRecorder::ConcatTransform(const AffineTransform &transform) noexcept
  {
    if (transform.IsIdentity())
    {
      return;
    }
    CurrentState().Transform.Multiply(transform);
    _items.emplace_back(dl::ConcatenateTransform(transform));
  }

  void DisplayListRecorder::ApplyDeviceScaleFactor(float scaleFactor) noexcept
  {
    // The transform is scaled here rather than through Scale, as the item scales when it's replayed.
    // FIXME: This changes the base transform, which invalidates cached extents; only call it early on?
    CurrentState().Transform.Scale({scaleFactor, scaleFactor});
    _items.emplace_back(dl::ApplyDeviceScaleFactor(scaleFactor));
  }

  void DisplayListRecorder::ResetClip() noexcept
  {
    // The clip bounds are in device coordinates, as the initial clip is kept.
    CurrentState().ClipBounds = _initialClip;
    _items.emplace_back(dl::ResetClip());
    Clip(InitialClip());
  }

  void DisplayListRecorder::Clip(const RectF &rect) noexcept
  {
    ClipBoundsTo(rect);
    _items.emplace_back(dl::Clip(rect));
  }

  void DisplayListRecorder::ClipRoundedRect(const RoundedRect &rect) noexcept
  {
    ClipBoundsTo(rect.Rect());
    _items.emplace_back(dl::ClipRoundedRect(rect));
  }

  void DisplayListRecorder::ClipPath(const Path &path, WindRule rule) noexcept
  {
    ClipBoundsTo(path.FastBoundingRect());
    _items.emplace_back(dl::ClipPath(path, rule));
  }

  void DisplayListRecorder::ClipToImageBuffer(ImageBuffer &imageBuffer, const RectF &destinationRect) noexcept
  {
    ClipBoundsTo(destinationRect);
    _items.emplace_back(dl::ClipToImageBuffer(imageBuffer, destinationRect));
  }

  // FIXME: Clipping out could narrow the clip bounds.
  void DisplayListRecorder::ClipOut(const RectF &rect) noexcept
  {
    AppendDrawingItem(dl::ClipOut(rect));
  }

  void DisplayListRecorder::ClipOutRoundedRect(const RoundedRect &rect) noexcept
  {
    AppendDrawingItem(dl::ClipOutRoundedRect(rect));
  }

  void DisplayListRecorder::ClipOut(const Path &path) noexcept
  {
    AppendDrawingItem(dl::ClipOutToPath(path));
  }

  void DisplayListRecorder::BeginTransparencyLayer(float opacity) noexcept
  {
    GraphicsContext::BeginTransparencyLayer(opacity);
    AppendStateChangeItemIfNecessary();
    // The filter is this layer's alone: one in it, or the next, can have the same.
    const auto filter = GetLayerFilter();
    _state.TakeLayerFilter();
    CurrentState().State.TakeLayerFilter();
    if (CurrentState().LastDrawingState)
    {
      CurrentState().LastDrawingState->TakeLayerFilter();
    }
    PushState(GraphicsContextState::Purpose::TransparencyLayer);
    _items.emplace_back(dl::BeginTransparencyLayer(opacity));
    auto &state = CurrentState();
    if (const auto inverse = filter ? state.Transform.Inverse() : null)
    {
      state.ClipBounds =
        state.Transform.MapRect(LayerFilterSource(*filter, inverse->MapRect(state.ClipBounds)));
    }
  }

  void DisplayListRecorder::BeginTransparencyLayer(CompositeOperator compositeOperator,
                                                   krys::BlendMode blendMode) noexcept
  {
    GraphicsContext::BeginTransparencyLayer(compositeOperator, blendMode);
    PushState(GraphicsContextState::Purpose::TransparencyLayer);
    _items.emplace_back(dl::BeginTransparencyLayerWithCompositeMode({compositeOperator, blendMode}));
  }

  void DisplayListRecorder::EndTransparencyLayer() noexcept
  {
    if (_stateStack.size() <= 1)
    {
      return;
    }
    GraphicsContext::EndTransparencyLayer();
    AppendStateChangeItemIfNecessary();
    _stateStack.pop_back();
    GraphicsContext::Restore(GraphicsContextState::Purpose::TransparencyLayer);
    _items.emplace_back(dl::EndTransparencyLayer());
  }

  void DisplayListRecorder::DrawGlyphs(const Font &font, Span<const text::Glyph> glyphs,
                                       Span<const SizeF> advances, const PointF &localAnchor) noexcept
  {
    AppendDrawingItem(dl::DrawGlyphs(GlyphRun::Create(font, glyphs, advances), localAnchor));
  }

  void DisplayListRecorder::DrawGlyphRun(const GlyphRun &glyphs, const PointF &point) noexcept
  {
    AppendDrawingItem(dl::DrawGlyphs(ShareRef(glyphs), point));
  }

  void DisplayListRecorder::DrawDisplayList(const DisplayList &displayList) noexcept
  {
    AppendDrawingItem(dl::DrawDisplayList(ShareRef(displayList)));
  }

  void DisplayListRecorder::DrawControlPart(ControlPart &part, const RoundedRect &borderRect,
                                            float deviceScaleFactor, const ControlStyle &style) noexcept
  {
    AppendDrawingItem(dl::DrawControlPart(part, borderRect, deviceScaleFactor, style));
  }

  void DisplayListRecorder::DrawNativeImage(NativeImage &image, const RectF &destRect, const RectF &srcRect,
                                            ImagePaintingOptions options) noexcept
  {
    AppendDrawingItem(dl::DrawNativeImage(image, destRect, srcRect, options));
  }

  void DisplayListRecorder::DrawPattern(NativeImage &image, const RectF &destRect, const RectF &tileRect,
                                        const AffineTransform &patternTransform, const PointF &phase,
                                        const SizeF &spacing, ImagePaintingOptions options) noexcept
  {
    AppendDrawingItem(
      dl::DrawPatternNativeImage(image, destRect, tileRect, patternTransform, phase, spacing, options));
  }

  void DisplayListRecorder::DrawFilteredImageBuffer(ImageBuffer *sourceImage, const RectF &sourceImageRect,
                                                    const ResolvedFilter &filter) noexcept
  {
    AppendDrawingItem(dl::DrawFilteredImageBuffer(ShareRefPtr(sourceImage), sourceImageRect, filter));
  }

  void DisplayListRecorder::DrawImageBuffer(ImageBuffer &imageBuffer, const RectF &destRect,
                                            const RectF &srcRect, ImagePaintingOptions options) noexcept
  {
    AppendDrawingItem(dl::DrawImageBuffer(imageBuffer, destRect, srcRect, options));
  }

  void DisplayListRecorder::DrawPattern(ImageBuffer &imageBuffer, const RectF &destRect,
                                        const RectF &tileRect, const AffineTransform &patternTransform,
                                        const PointF &phase, const SizeF &spacing,
                                        ImagePaintingOptions options) noexcept
  {
    AppendDrawingItem(
      dl::DrawPatternImageBuffer(imageBuffer, destRect, tileRect, patternTransform, phase, spacing, options));
  }

  void DisplayListRecorder::DrawRect(const RectF &rect, float lineWidth) noexcept
  {
    AppendDrawingItem(dl::DrawRect(rect, lineWidth));
  }

  void DisplayListRecorder::DrawLine(const PointF &point1, const PointF &point2) noexcept
  {
    AppendDrawingItem(dl::DrawLine(point1, point2));
  }

  void DisplayListRecorder::DrawLinesForText(const PointF &point, float thickness,
                                             Span<const SegmentF> lineSegments, bool printing,
                                             bool doubleLines, web::LineStyle style) noexcept
  {
    AppendDrawingItem(dl::DrawLinesForText(point, lineSegments, thickness, printing, doubleLines, style));
  }

  void DisplayListRecorder::DrawDotsForDocumentMarker(const RectF &rect,
                                                      DocumentMarkerLineStyle style) noexcept
  {
    AppendDrawingItem(dl::DrawDotsForDocumentMarker(rect, style));
  }

  void DisplayListRecorder::DrawEllipse(const RectF &rect) noexcept
  {
    AppendDrawingItem(dl::DrawEllipse(rect));
  }

  void DisplayListRecorder::DrawPath(const Path &path) noexcept
  {
    AppendDrawingItem(dl::DrawPath(path));
  }

  void DisplayListRecorder::DrawFocusRing(const Path &path, float outlineWidth, const Colour &color) noexcept
  {
    AppendDrawingItem(dl::DrawFocusRingPath(path, outlineWidth, color));
  }

  void DisplayListRecorder::DrawFocusRing(const List<RectF> &rects, float outlineOffset, float outlineWidth,
                                          const Colour &color) noexcept
  {
    AppendDrawingItem(dl::DrawFocusRingRects(rects, outlineOffset, outlineWidth, color));
  }

  void DisplayListRecorder::FillRect(const RectF &rect, RequiresClipToRect requiresClipToRect) noexcept
  {
    AppendDrawingItem(dl::FillRect(rect, requiresClipToRect));
  }

  void DisplayListRecorder::FillRect(const RectF &rect, const Colour &color) noexcept
  {
    AppendDrawingItem(dl::FillRectWithColor(rect, color));
  }

  void DisplayListRecorder::FillRect(const RectF &rect, Gradient &gradient) noexcept
  {
    AppendDrawingItem(dl::FillRectWithGradient(rect, gradient));
  }

  void DisplayListRecorder::FillRect(const RectF &rect, Gradient &gradient,
                                     const AffineTransform &gradientSpaceTransform,
                                     RequiresClipToRect requiresClipToRect) noexcept
  {
    AppendDrawingItem(
      dl::FillRectWithGradientAndSpaceTransform(rect, gradient, gradientSpaceTransform, requiresClipToRect));
  }

  void DisplayListRecorder::FillRect(const RectF &rect, const Colour &color, CompositeOperator op,
                                     krys::BlendMode mode) noexcept
  {
    AppendDrawingItem(dl::FillCompositedRect(rect, color, op, mode));
  }

  void DisplayListRecorder::FillRoundedRect(const RoundedRect &rect, const Colour &color,
                                            krys::BlendMode mode) noexcept
  {
    AppendDrawingItem(dl::FillRoundedRect(rect, color, mode));
  }

  void DisplayListRecorder::FillRectWithRoundedHole(const RectF &rect, const RoundedRect &roundedRect,
                                                    const Colour &color) noexcept
  {
    AppendDrawingItem(dl::FillRectWithRoundedHole(rect, roundedRect, color));
  }

  void DisplayListRecorder::FillPath(const Path &path) noexcept
  {
    AppendDrawingItem(dl::FillPath(path));
  }

  void DisplayListRecorder::FillEllipse(const RectF &rect) noexcept
  {
    AppendDrawingItem(dl::FillEllipse(rect));
  }

  void DisplayListRecorder::StrokeRect(const RectF &rect, float width) noexcept
  {
    AppendDrawingItem(dl::StrokeRect(rect, width));
  }

  void DisplayListRecorder::StrokePath(const Path &path) noexcept
  {
    AppendDrawingItem(dl::StrokePath(path));
  }

  void DisplayListRecorder::StrokeEllipse(const RectF &rect) noexcept
  {
    AppendDrawingItem(dl::StrokeEllipse(rect));
  }

  void DisplayListRecorder::ClearRect(const RectF &rect) noexcept
  {
    AppendDrawingItem(dl::ClearRect(rect));
  }

  void DisplayListRecorder::AppendStateChangeItemIfNecessary() noexcept
  {
    auto &state = CurrentState().State;
    auto changes = state.Changes();
    if (!changes)
    {
      return;
    }

    auto recordFullItem = [&]
    {
      _items.emplace_back(dl::SetState(state));
      state.DidApplyChanges();
      CurrentState().LastDrawingState = state;
    };

    // Only colours and a thickness changing are recorded inline.
    if (!changes.ContainsOnly({GraphicsContextState::Change::FillBrush,
                               GraphicsContextState::Change::StrokeBrush,
                               GraphicsContextState::Change::StrokeThickness}))
    {
      recordFullItem();
      return;
    }

    Maybe<packed_colour::RGBA> fillColor;
    if (changes.contains(GraphicsContextState::Change::FillBrush))
    {
      fillColor = state.FillBrush().PackedColor();
      if (!fillColor)
      {
        recordFullItem();
        return;
      }
    }

    Maybe<packed_colour::RGBA> strokeColor;
    if (changes.contains(GraphicsContextState::Change::StrokeBrush))
    {
      strokeColor = state.StrokeBrush().PackedColor();
      if (!strokeColor)
      {
        recordFullItem();
        return;
      }
    }

    Maybe<float> strokeThickness;
    if (changes.contains(GraphicsContextState::Change::StrokeThickness))
    {
      strokeThickness = state.StrokeThickness();
    }

    if (fillColor)
    {
      _items.emplace_back(dl::SetInlineFillColor(*fillColor));
    }
    if (strokeColor || strokeThickness)
    {
      _items.emplace_back(dl::SetInlineStroke(strokeColor, strokeThickness));
    }
    state.DidApplyChanges();
    CurrentState().LastDrawingState = state;
  }
}
