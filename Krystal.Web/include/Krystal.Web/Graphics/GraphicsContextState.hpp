/*
 * Copyright (C) 2022-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Paint/DropShadow.hpp"
#include "Krystal.Paint/LayerFilter.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Graphics/SourceBrush.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web
{
  /// @brief A part of a graphics context's state that can change.
  enum class GraphicsContextStateChange : uint8
  {
    FillBrush,
    FillRule,

    StrokeBrush,
    StrokeThickness,
    /// @brief The stroke style's caps, joins, miter limit and dashes; its width is the stroke thickness.
    StrokeStyle,
    LineStyle,

    CompositeMode,
    DropShadow,
    LayerFilter,

    Alpha,
    TextDrawingMode,
    ImageInterpolationQuality,

    ShouldAntialias,
    ShouldSmoothFonts,
    ShouldSubpixelQuantizeFonts,
    ShadowsIgnoreTransforms,
    DrawLuminanceMask,
  };

  consteval GraphicsContextStateChange MaxEnumValue(GraphicsContextStateChange) noexcept
  {
    return GraphicsContextStateChange::DrawLuminanceMask;
  }

  /// @brief A graphics context's drawing state, with the changes made to it since they were last applied.
  class GraphicsContextState
  {
  public:
    using Change = GraphicsContextStateChange;
    using ChangeFlags = EnumSet<Change>;

    struct ChangeIndex
    {
      KRYS_NODISCARD constexpr Change ToChange() const noexcept
      {
        return static_cast<Change>(Value);
      }

      uint32 Value;
    };

    KRYS_NODISCARD static constexpr ChangeIndex ToIndex(Change change) noexcept
    {
      return {static_cast<uint32>(change)};
    }

    constexpr static ChangeFlags BasicChangeFlags {Change::StrokeThickness, Change::StrokeBrush,
                                                   Change::FillBrush};
    constexpr static ChangeFlags StrokeChangeFlags {Change::StrokeThickness, Change::StrokeBrush};

    enum class Purpose : uint8
    {
      Initial,
      SaveRestore,
      TransparencyLayer,
    };

  private:
    SourceBrush _fillBrush {Colour::black};
    SourceBrush _strokeBrush {Colour::black};
    ChangeFlags _changeFlags;
    /// @brief How strokes are drawn; its width is the stroke thickness. The miter limit starts at 4, as
    /// SVG's.
    krys::StrokeStyle _strokeStyle {.Width = 0.f, .MiterLimit = 4.f};
    WindRule _fillRule {WindRule::NonZero};
    web::LineStyle _lineStyle {web::LineStyle::Solid};

    CompositeMode _compositeMode {CompositeOperator::SourceOver, BlendMode::Normal};
    Maybe<krys::DropShadow> _dropShadow;
    Maybe<krys::LayerFilter> _layerFilter;

    float _alpha {1};
    InterpolationQuality _imageInterpolationQuality {InterpolationQuality::Default};
    TextDrawingModeFlags _textDrawingMode {web::TextDrawingMode::Fill};

    bool _shouldAntialias {true};
    bool _shouldSmoothFonts {true};
    bool _shouldSubpixelQuantizeFonts {true};
    bool _shadowsIgnoreTransforms {false};
    bool _drawLuminanceMask {false};

    Purpose _purpose {Purpose::Initial};

  public:
    GraphicsContextState(const ChangeFlags & = {},
                         InterpolationQuality = InterpolationQuality::Default) noexcept;

    void Repurpose(Purpose) noexcept;

    KRYS_NODISCARD GraphicsContextState Clone(Purpose) const noexcept;

    KRYS_NODISCARD ChangeFlags Changes() const noexcept
    {
      return _changeFlags;
    }

    void DidApplyChanges() noexcept
    {
      _changeFlags = {};
    }

    KRYS_NODISCARD SourceBrush &FillBrush() noexcept
    {
      return _fillBrush;
    }

    KRYS_NODISCARD const SourceBrush &FillBrush() const noexcept
    {
      return _fillBrush;
    }

    void SetFillBrush(const SourceBrush &brush) noexcept
    {
      SetProperty(Change::FillBrush, &GraphicsContextState::_fillBrush, brush);
    }

    void SetFillColor(const Colour &color) noexcept
    {
      SetProperty(Change::FillBrush, &GraphicsContextState::_fillBrush, SourceBrush {color});
    }

    void SetFillGradient(Ref<Gradient> &&gradient, const AffineTransform &spaceTransform) noexcept
    {
      _fillBrush.SetGradient(krys::move(gradient), spaceTransform);
      _changeFlags.Add(Change::FillBrush);
    }

    void SetFillPattern(Ref<Pattern> &&pattern) noexcept
    {
      _fillBrush.SetPattern(krys::move(pattern));
      _changeFlags.Add(Change::FillBrush);
    }

    KRYS_NODISCARD WindRule FillRule() const noexcept
    {
      return _fillRule;
    }

    void SetFillRule(WindRule fillRule) noexcept
    {
      SetProperty(Change::FillRule, &GraphicsContextState::_fillRule, fillRule);
    }

    KRYS_NODISCARD SourceBrush &StrokeBrush() noexcept
    {
      return _strokeBrush;
    }

    KRYS_NODISCARD const SourceBrush &StrokeBrush() const noexcept
    {
      return _strokeBrush;
    }

    void SetStrokeBrush(const SourceBrush &brush) noexcept
    {
      SetProperty(Change::StrokeBrush, &GraphicsContextState::_strokeBrush, brush);
    }

    void SetStrokeColor(const Colour &color) noexcept
    {
      SetProperty(Change::StrokeBrush, &GraphicsContextState::_strokeBrush, SourceBrush {color});
    }

    void SetStrokeGradient(Ref<Gradient> &&gradient, const AffineTransform &spaceTransform) noexcept
    {
      _strokeBrush.SetGradient(krys::move(gradient), spaceTransform);
      _changeFlags.Add(Change::StrokeBrush);
    }

    void SetStrokePattern(Ref<Pattern> &&pattern) noexcept
    {
      _strokeBrush.SetPattern(krys::move(pattern));
      _changeFlags.Add(Change::StrokeBrush);
    }

    KRYS_NODISCARD float StrokeThickness() const noexcept
    {
      return _strokeStyle.Width;
    }

    void SetStrokeThickness(float strokeThickness) noexcept
    {
      SetStrokeStyleProperty(Change::StrokeThickness, &krys::StrokeStyle::Width, strokeThickness);
    }

    KRYS_NODISCARD const krys::StrokeStyle &GetStrokeStyle() const noexcept
    {
      return _strokeStyle;
    }

    void SetLineCap(LineCap lineCap) noexcept
    {
      SetStrokeStyleProperty(Change::StrokeStyle, &krys::StrokeStyle::Cap, lineCap);
    }

    void SetLineJoin(LineJoin lineJoin) noexcept
    {
      SetStrokeStyleProperty(Change::StrokeStyle, &krys::StrokeStyle::Join, lineJoin);
    }

    void SetMiterLimit(float miterLimit) noexcept
    {
      SetStrokeStyleProperty(Change::StrokeStyle, &krys::StrokeStyle::MiterLimit, miterLimit);
    }

    /// @brief Alternating dash and gap lengths, starting @p dashOffset into the pattern; none for a solid
    /// stroke.
    void SetLineDash(List<float> dashes, float dashOffset) noexcept
    {
      SetStrokeStyleProperty(Change::StrokeStyle, &krys::StrokeStyle::Dashes, krys::move(dashes));
      SetStrokeStyleProperty(Change::StrokeStyle, &krys::StrokeStyle::DashOffset, dashOffset);
    }

    KRYS_NODISCARD web::LineStyle GetLineStyle() const noexcept
    {
      return _lineStyle;
    }

    void SetLineStyle(web::LineStyle lineStyle) noexcept
    {
      SetProperty(Change::LineStyle, &GraphicsContextState::_lineStyle, lineStyle);
    }

    KRYS_NODISCARD const CompositeMode &GetCompositeMode() const noexcept
    {
      return _compositeMode;
    }

    void SetCompositeMode(CompositeMode compositeMode) noexcept
    {
      SetProperty(Change::CompositeMode, &GraphicsContextState::_compositeMode, compositeMode);
    }

    KRYS_NODISCARD const Maybe<krys::DropShadow> &DropShadow() const noexcept
    {
      return _dropShadow;
    }

    void SetDropShadow(const Maybe<krys::DropShadow> &dropShadow) noexcept
    {
      SetProperty(Change::DropShadow, &GraphicsContextState::_dropShadow, dropShadow);
    }

    /// @brief The filter the next transparency layer is composited with, in the current coordinates.
    KRYS_NODISCARD const Maybe<krys::LayerFilter> &GetLayerFilter() const noexcept
    {
      return _layerFilter;
    }

    void SetLayerFilter(const Maybe<krys::LayerFilter> &layerFilter) noexcept
    {
      SetProperty(Change::LayerFilter, &GraphicsContextState::_layerFilter, layerFilter);
    }

    KRYS_NODISCARD float Alpha() const noexcept
    {
      return _alpha;
    }

    void SetAlpha(float alpha) noexcept
    {
      SetProperty(Change::Alpha, &GraphicsContextState::_alpha, alpha);
    }

    KRYS_NODISCARD InterpolationQuality ImageInterpolationQuality() const noexcept
    {
      return _imageInterpolationQuality;
    }

    void SetImageInterpolationQuality(InterpolationQuality imageInterpolationQuality) noexcept
    {
      SetProperty(Change::ImageInterpolationQuality, &GraphicsContextState::_imageInterpolationQuality,
                  imageInterpolationQuality);
    }

    KRYS_NODISCARD TextDrawingModeFlags GetTextDrawingMode() const noexcept
    {
      return _textDrawingMode;
    }

    void SetTextDrawingMode(TextDrawingModeFlags textDrawingMode) noexcept
    {
      SetProperty(Change::TextDrawingMode, &GraphicsContextState::_textDrawingMode, textDrawingMode);
    }

    KRYS_NODISCARD bool ShouldAntialias() const noexcept
    {
      return _shouldAntialias;
    }

    void SetShouldAntialias(bool shouldAntialias) noexcept
    {
      SetProperty(Change::ShouldAntialias, &GraphicsContextState::_shouldAntialias, shouldAntialias);
    }

    KRYS_NODISCARD bool ShouldSmoothFonts() const noexcept
    {
      return _shouldSmoothFonts;
    }

    void SetShouldSmoothFonts(bool shouldSmoothFonts) noexcept
    {
      SetProperty(Change::ShouldSmoothFonts, &GraphicsContextState::_shouldSmoothFonts, shouldSmoothFonts);
    }

    KRYS_NODISCARD bool ShouldSubpixelQuantizeFonts() const noexcept
    {
      return _shouldSubpixelQuantizeFonts;
    }

    void SetShouldSubpixelQuantizeFonts(bool shouldSubpixelQuantizeFonts) noexcept
    {
      SetProperty(Change::ShouldSubpixelQuantizeFonts, &GraphicsContextState::_shouldSubpixelQuantizeFonts,
                  shouldSubpixelQuantizeFonts);
    }

    KRYS_NODISCARD bool ShadowsIgnoreTransforms() const noexcept
    {
      return _shadowsIgnoreTransforms;
    }

    void SetShadowsIgnoreTransforms(bool shadowsIgnoreTransforms) noexcept
    {
      SetProperty(Change::ShadowsIgnoreTransforms, &GraphicsContextState::_shadowsIgnoreTransforms,
                  shadowsIgnoreTransforms);
    }

    KRYS_NODISCARD bool DrawLuminanceMask() const noexcept
    {
      return _drawLuminanceMask;
    }

    void SetDrawLuminanceMask(bool drawLuminanceMask) noexcept
    {
      SetProperty(Change::DrawLuminanceMask, &GraphicsContextState::_drawLuminanceMask, drawLuminanceMask);
    }

    void MergeLastChanges(const GraphicsContextState &,
                          const Maybe<GraphicsContextState> &lastDrawingState = std::nullopt) noexcept;

    void MergeSingleChange(const GraphicsContextState &, ChangeIndex,
                           const Maybe<GraphicsContextState> &lastDrawingState = std::nullopt) noexcept;

    void MergeAllChanges(const GraphicsContextState &) noexcept;

    KRYS_NODISCARD Purpose GetPurpose() const noexcept
    {
      return _purpose;
    }

    TextStream &Dump(TextStream &) const noexcept;

  private:
    template <typename T>
    void SetProperty(Change change, T GraphicsContextState::*property, const T &value) noexcept
    {
      if (this->*property == value)
      {
        return;
      }
      this->*property = value;
      _changeFlags.Add(change);
    }

    template <typename T>
    void SetStrokeStyleProperty(Change change, T krys::StrokeStyle::*property, T value) noexcept
    {
      if (_strokeStyle.*property == value)
      {
        return;
      }
      _strokeStyle.*property = krys::move(value);
      _changeFlags.Add(change);
    }
  };

  TextStream &operator<<(TextStream &ts, GraphicsContextState::Change change) noexcept;

  TextStream &operator<<(TextStream &ts, const GraphicsContextState &state) noexcept;
}
