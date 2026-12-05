/*
 * Copyright (C) 2006-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Image/ImageOrientation.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/Geometry/DOMMatrix2DInit.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelector.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Html/Canvas/CanvasDirection.hpp"
#include "Krystal.Web/Html/Canvas/CanvasFillRule.hpp"
#include "Krystal.Web/Html/Canvas/CanvasFontKerning.hpp"
#include "Krystal.Web/Html/Canvas/CanvasFontStretch.hpp"
#include "Krystal.Web/Html/Canvas/CanvasFontVariantCaps.hpp"
#include "Krystal.Web/Html/Canvas/CanvasLayerContextSwitcher.hpp"
#include "Krystal.Web/Html/Canvas/CanvasLineCap.hpp"
#include "Krystal.Web/Html/Canvas/CanvasLineJoin.hpp"
#include "Krystal.Web/Html/Canvas/CanvasPath.hpp"
#include "Krystal.Web/Html/Canvas/CanvasRenderingContext.hpp"
#include "Krystal.Web/Html/Canvas/CanvasRenderingContext2DSettings.hpp"
#include "Krystal.Web/Html/Canvas/CanvasStyle.hpp"
#include "Krystal.Web/Html/Canvas/CanvasTextAlign.hpp"
#include "Krystal.Web/Html/Canvas/CanvasTextBaseline.hpp"
#include "Krystal.Web/Html/Canvas/CanvasTextRendering.hpp"
#include "Krystal.Web/Html/Canvas/ImageSmoothingQuality.hpp"

namespace krys::web
{
  class PixelBuffer;
  class CachedImage;
  class DOMMatrix;
  class Document;
  struct FilterChain;
  class GraphicsContext;
  class HTMLCanvasElement;
  class HTMLImageElement;
  class ImageBuffer;
  class Path;
  class RenderElement;
  class RenderObject;
  class SVGImageElement;
}

namespace krys::web::html
{
  class CanvasBase;
  class CanvasGradient;
  class CanvasPattern;
  class ImageData;
  struct ImageDataSettings;
  class Path2D;
  class TextMetrics;

  /// @brief What a 2D context draws images from.
  /// @see https://html.spec.whatwg.org/multipage/canvas.html#canvasimagesource
  // FIXME: `<video>`, once there are media elements; `ImageBitmap`, `OffscreenCanvas` and video frames aren't
  // planned.
  using CanvasImageSource =
    Variant<RefPtr<HTMLImageElement>, RefPtr<SVGImageElement>, RefPtr<HTMLCanvasElement>>;

  /// @brief The 2D context's state and drawing, shared by the contexts that draw like it.
  /// @see https://html.spec.whatwg.org/multipage/canvas.html#2dcontext
  class CanvasRenderingContext2DBase : public CanvasRenderingContext, public CanvasPath
  {
    friend class CanvasFilterContextSwitcher;
    friend class CanvasLayerContextSwitcher;

  private:
    constexpr static html::ImageSmoothingQuality DefaultSmoothingQuality = html::ImageSmoothingQuality::Low;

  public:
    using Direction = CanvasDirection;

    /// @brief The font text is drawn with, kept up to date with the web fonts of the selector it's
    /// resolved against.
    /// @note All font operations go through the proxy, so that it stays registered with the selector of the
    /// font it holds.
    class FontProxy final : public FontSelectorClient
    {
    private:
      FontCascade _font;

    public:
      FontProxy() noexcept = default;

      ~FontProxy() noexcept override;

      FontProxy(const FontProxy &) noexcept;

      FontProxy &operator=(const FontProxy &) noexcept;

      /// @brief Whether a font has been set: the proxy has a selector.
      KRYS_NODISCARD bool Realized() const noexcept
      {
        return _font.GetFontSelector();
      }

      /// @brief Holds @p fontCascade, resolved against @p fontSelector.
      void Initialize(FontSelector &fontSelector, const FontCascade &fontCascade) noexcept;

      KRYS_NODISCARD const FontMetrics &MetricsOfPrimaryFont() const noexcept;

      KRYS_NODISCARD const FontCascadeDescription &GetFontDescription() const noexcept;

      KRYS_NODISCARD float Width(const TextRun &, GlyphOverflow * = nullptr) const noexcept;

      void DrawBidiText(GraphicsContext &, const TextRun &, const PointF &,
                        FontCascade::CustomFontNotReadyAction) const noexcept;

      KRYS_NODISCARD bool IsPopulated() const noexcept
      {
        return _font.Fonts();
      }

      KRYS_NODISCARD const FontCascade &GetFontCascade() const noexcept
      {
        return _font;
      }

      KRYS_NODISCARD float LetterSpacing() const noexcept
      {
        return _font.LetterSpacing();
      }

      void SetLetterSpacing(float letterSpacing) noexcept
      {
        _font.SetLetterSpacing(letterSpacing);
      }

      KRYS_NODISCARD float WordSpacing() const noexcept
      {
        return _font.WordSpacing();
      }

      void SetWordSpacing(float wordSpacing) noexcept
      {
        _font.SetWordSpacing(wordSpacing);
      }

    private:
      void Update(FontSelector &) noexcept;

      void FontsNeedUpdate(FontSelector &) noexcept final;
    };

    struct State final
    {
      State() noexcept;

      DOMString UnparsedStrokeColor;
      DOMString UnparsedFillColor;
      CanvasStyle StrokeStyle;
      CanvasStyle FillStyle;
      double LineWidth {1};
      LineCap LineCap {LineCap::Butt};
      LineJoin LineJoin {LineJoin::Miter};
      double MiterLimit {10};
      SizeF ShadowOffset;
      float ShadowBlur {0};
      Colour ShadowColor;
      double GlobalAlpha {1};
      CompositeOperator GlobalComposite {CompositeOperator::SourceOver};
      BlendMode GlobalBlend {BlendMode::Normal};
      AffineTransform Transform;
      Maybe<AffineTransform> TransformInverse;
      List<double> LineDash;
      double LineDashOffset {0};
      bool ImageSmoothingEnabled {true};
      html::ImageSmoothingQuality ImageSmoothingQuality {DefaultSmoothingQuality};
      web::TextAlign TextAlign {StartTextAlign};
      web::TextBaseline TextBaseline {AlphabeticTextBaseline};
      CanvasRenderingContext2DBase::Direction Direction {Direction::Inherit};

      DOMString FilterString;
      css::computed::Filter Filter;

      DOMString LetterSpacing;
      DOMString WordSpacing;

      DOMString UnparsedFont;
      FontProxy Font;

      CanvasFontKerning FontKerning {CanvasFontKerning::Auto};
      CanvasFontStretch FontStretch {CanvasFontStretch::Normal};
      CanvasFontVariantCaps FontVariantCaps {CanvasFontVariantCaps::Normal};
      CanvasTextRendering TextRendering {CanvasTextRendering::Auto};
      DOMString Lang;

      RefPtr<CanvasLayerContextSwitcher> TargetSwitcher;

      KRYS_NODISCARD CanvasLineCap GetCanvasLineCap() const noexcept;

      KRYS_NODISCARD CanvasLineJoin GetCanvasLineJoin() const noexcept;

      KRYS_NODISCARD CanvasTextAlign GetCanvasTextAlign() const noexcept;

      KRYS_NODISCARD CanvasTextBaseline GetCanvasTextBaseline() const noexcept;

      KRYS_NODISCARD DOMString GlobalCompositeOperationString() const noexcept;

      KRYS_NODISCARD DOMString ShadowColorString() const noexcept;

      /// @brief The font, serialised without its line height; `10px sans-serif` until one is set.
      KRYS_NODISCARD DOMString FontString() const noexcept;
    };

    using StyleVariant = Variant<DOMString, RefPtr<CanvasGradient>, RefPtr<CanvasPattern>>;

  private:
    enum class DidDrawOption : uint8
    {
      ApplyTransform = 1 << 0,
      ApplyShadow = 1 << 1,
      ApplyClip = 1 << 2,
      ApplyPostProcessing = 1 << 3,
      PreserveCachedContents = 1 << 4,
    };

    constexpr static uint32 MaxSaveCount = 1'024 * 16;

    struct CachedContentsTransparent
    {
    };

    struct CachedContentsUnknown
    {
    };

    struct CachedContentsImageData
    {
      CachedContentsImageData(CanvasRenderingContext2DBase &, Ref<PixelBuffer>) noexcept;

      Ref<PixelBuffer> Pixels;
      UniquePtr<Timer> EvictionTimer;
    };

    SmallList<State, 1> _stateStack;
    RectF _dirtyRect;
    uint32 _unrealizedSaveCount {0};
    bool _usesCSSCompatibilityParseMode;
    bool _hasDeferredOperations {false};
    CanvasRenderingContext2DSettings _settings;
    mutable Variant<CachedContentsTransparent, CachedContentsUnknown, CachedContentsImageData>
      _cachedContents;

  protected:
    constexpr static int32 DefaultFontSize = 10;
    constexpr static std::u8string_view DefaultFontFamily = u8"sans-serif";

  public:
    ~CanvasRenderingContext2DBase() noexcept override;

    KRYS_NODISCARD static ExceptionOr<Ref<CanvasGradient>> CreateLinearGradient(float x0, float y0, float x1,
                                                                                float y1) noexcept;

    KRYS_NODISCARD static ExceptionOr<Ref<CanvasGradient>>
      CreateRadialGradient(float x0, float y0, float r0, float x1, float y1, float r1) noexcept;

    KRYS_NODISCARD static ExceptionOr<Ref<CanvasGradient>> CreateConicGradient(float angleInRadians, float x,
                                                                               float y) noexcept;

#pragma region CanvasSettings Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvassettings

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-canvas-getcontextattributes
    KRYS_NODISCARD const CanvasRenderingContext2DSettings &GetContextAttributes() const noexcept
    {
      return _settings;
    }

#pragma endregion

#pragma region CanvasState Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasstate

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-save
    /// @brief Pushes a copy of the current drawing state onto the drawing state stack (once something
    /// changes it).
    void Save() noexcept
    {
      ++_unrealizedSaveCount;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-restore
    void Restore() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-reset
    void Reset() noexcept;

    /// @brief Whether the context has been lost; never, as there are no context loss events.
    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-iscontextlost
    KRYS_NODISCARD static constexpr bool IsContextLost() noexcept
    {
      return false;
    }

#pragma endregion

#pragma region CanvasTransform Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvastransform

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-scale
    void Scale(double sx, double sy) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-rotate
    void Rotate(double angleInRadians) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-translate
    void Translate(double tx, double ty) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-transform
    void Transform(double m11, double m12, double m21, double m22, double dx, double dy) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-gettransform
    KRYS_NODISCARD Ref<DOMMatrix> GetTransform() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-settransform
    void SetTransform(double m11, double m12, double m21, double m22, double dx, double dy) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-settransform
    ExceptionOr<void> SetTransform(DOMMatrix2DInit = {}) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-resettransform
    void ResetTransform() noexcept;

#pragma endregion

#pragma region CanvasCompositing Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvascompositing

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-globalalpha
    KRYS_NODISCARD double GlobalAlpha() const noexcept
    {
      return GetState().GlobalAlpha;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-globalalpha
    void SetGlobalAlpha(double) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-globalcompositeoperation
    KRYS_NODISCARD DOMString GlobalCompositeOperation() const noexcept
    {
      return GetState().GlobalCompositeOperationString();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-globalcompositeoperation
    void SetGlobalCompositeOperation(DOMStringView) noexcept;

#pragma endregion

#pragma region CanvasImageSmoothing Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasimagesmoothing

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-imagesmoothingenabled
    KRYS_NODISCARD bool ImageSmoothingEnabled() const noexcept
    {
      return GetState().ImageSmoothingEnabled;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-imagesmoothingenabled
    void SetImageSmoothingEnabled(bool) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-imagesmoothingquality
    void SetImageSmoothingQuality(ImageSmoothingQuality) noexcept;

#pragma endregion

#pragma region CanvasFillStrokeStyles Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasfillstrokestyles

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-strokestyle
    KRYS_NODISCARD StyleVariant StrokeStyle() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-strokestyle
    void SetStrokeStyle(DOMString) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-strokestyle
    void SetStrokeStyle(Ref<CanvasGradient> &&) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-strokestyle
    void SetStrokeStyle(Ref<CanvasPattern> &&) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fillstyle
    KRYS_NODISCARD StyleVariant FillStyle() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fillstyle
    void SetFillStyle(DOMString) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fillstyle
    void SetFillStyle(Ref<CanvasGradient> &&) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fillstyle
    void SetFillStyle(Ref<CanvasPattern> &&) noexcept;

    /// @brief A pattern of @p image repeated as @p repetition says; null if the image isn't ready yet.
    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-createpattern
    KRYS_NODISCARD ExceptionOr<RefPtr<CanvasPattern>> CreatePattern(CanvasImageSource image,
                                                                    DOMStringView repetition) noexcept;

#pragma endregion

#pragma region CanvasShadowStyles Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasshadowstyles

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowoffsetx
    KRYS_NODISCARD float ShadowOffsetX() const noexcept
    {
      return GetState().ShadowOffset.Width();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowoffsetx
    void SetShadowOffsetX(float) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowoffsety
    KRYS_NODISCARD float ShadowOffsetY() const noexcept
    {
      return GetState().ShadowOffset.Height();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowoffsety
    void SetShadowOffsetY(float) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowblur
    KRYS_NODISCARD float ShadowBlur() const noexcept
    {
      return GetState().ShadowBlur;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowblur
    void SetShadowBlur(float) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowcolor
    KRYS_NODISCARD DOMString ShadowColor() const noexcept
    {
      return GetState().ShadowColorString();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-shadowcolor
    void SetShadowColor(DOMStringView) noexcept;

#pragma endregion

#pragma region CanvasFilters Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasfilters

    /// @brief Sets the filter, a CSS `filter` value; ignored if it isn't one (or is empty).
    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-filter
    void SetFilterString(DOMStringView) noexcept;

#pragma endregion

#pragma region CanvasRect Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasrect

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-clearrect
    void ClearRect(double x, double y, double width, double height) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fillrect
    void FillRect(double x, double y, double width, double height) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-strokerect
    void StrokeRect(double x, double y, double width, double height) noexcept;

#pragma endregion

#pragma region CanvasDrawPath Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasdrawpath

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-beginpath
    void BeginPath() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fill
    void Fill(CanvasFillRule = CanvasFillRule::Nonzero) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fill
    void Fill(const Path2D &, CanvasFillRule = CanvasFillRule::Nonzero) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-stroke
    void Stroke() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-stroke
    void Stroke(const Path2D &) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-clip
    void Clip(CanvasFillRule = CanvasFillRule::Nonzero) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-clip
    void Clip(const Path2D &, CanvasFillRule = CanvasFillRule::Nonzero) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-ispointinpath
    KRYS_NODISCARD bool IsPointInPath(double x, double y, CanvasFillRule = CanvasFillRule::Nonzero) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-ispointinpath
    KRYS_NODISCARD bool IsPointInPath(const Path2D &, double x, double y,
                                      CanvasFillRule = CanvasFillRule::Nonzero) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-ispointinstroke
    KRYS_NODISCARD bool IsPointInStroke(double x, double y) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-ispointinstroke
    KRYS_NODISCARD bool IsPointInStroke(const Path2D &, double x, double y) noexcept;

#pragma endregion

#pragma region CanvasDrawImage Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasdrawimage

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-drawimage
    ExceptionOr<void> DrawImage(CanvasImageSource, float dx, float dy) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-drawimage
    ExceptionOr<void> DrawImage(CanvasImageSource, float dx, float dy, float dw, float dh) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-drawimage
    ExceptionOr<void> DrawImage(CanvasImageSource, float sx, float sy, float sw, float sh, float dx, float dy,
                                float dw, float dh) noexcept;

#pragma endregion

#pragma region CanvasImageData Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvasimagedata

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-createimagedata
    KRYS_NODISCARD ExceptionOr<Ref<ImageData>> CreateImageData(ImageData &) const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-createimagedata
    KRYS_NODISCARD ExceptionOr<Ref<ImageData>> CreateImageData(int32 width, int32 height,
                                                               Maybe<ImageDataSettings>) const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-getimagedata
    KRYS_NODISCARD ExceptionOr<Ref<ImageData>> GetImageData(int32 sx, int32 sy, int32 sw, int32 sh,
                                                            Maybe<ImageDataSettings>) const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-putimagedata-short
    ExceptionOr<void> PutImageData(ImageData &, int32 dx, int32 dy) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-putimagedata-short
    ExceptionOr<void> PutImageData(ImageData &, int32 dx, int32 dy, int32 dirtyX, int32 dirtyY,
                                   int32 dirtyWidth, int32 dirtyHeight) noexcept;

#pragma endregion

#pragma region CanvasPathDrawingStyles Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvaspathdrawingstyles

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linewidth
    KRYS_NODISCARD double LineWidth() const noexcept
    {
      return GetState().LineWidth;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linewidth
    void SetLineWidth(double) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linecap
    KRYS_NODISCARD CanvasLineCap LineCap() const noexcept
    {
      return GetState().GetCanvasLineCap();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linecap
    void SetLineCap(CanvasLineCap) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linejoin
    KRYS_NODISCARD CanvasLineJoin LineJoin() const noexcept
    {
      return GetState().GetCanvasLineJoin();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linejoin
    void SetLineJoin(CanvasLineJoin) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-miterlimit
    KRYS_NODISCARD double MiterLimit() const noexcept
    {
      return GetState().MiterLimit;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-miterlimit
    void SetMiterLimit(double) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-setlinedash
    void SetLineDash(const List<double> &) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-getlinedash
    KRYS_NODISCARD const List<double> &GetLineDash() const noexcept
    {
      return GetState().LineDash;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linedashoffset
    KRYS_NODISCARD double LineDashOffset() const noexcept
    {
      return GetState().LineDashOffset;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-linedashoffset
    void SetLineDashOffset(double) noexcept;

#pragma endregion

#pragma region CanvasTextDrawingStyles Mixin - https://html.spec.whatwg.org/multipage/canvas.html#canvastextdrawingstyles

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-lang
    KRYS_NODISCARD const DOMString &Lang() const noexcept
    {
      return GetState().Lang;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-lang
    void SetLang(DOMStringView) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-font
    KRYS_NODISCARD DOMString Font() const noexcept
    {
      return GetState().FontString();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-textalign
    KRYS_NODISCARD CanvasTextAlign TextAlign() const noexcept
    {
      return GetState().GetCanvasTextAlign();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-textalign
    void SetTextAlign(CanvasTextAlign) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-textbaseline
    KRYS_NODISCARD CanvasTextBaseline TextBaseline() const noexcept
    {
      return GetState().GetCanvasTextBaseline();
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-textbaseline
    void SetTextBaseline(CanvasTextBaseline) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-direction
    void SetDirection(Direction) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-letterspacing
    KRYS_NODISCARD const DOMString &LetterSpacing() const noexcept
    {
      return GetState().LetterSpacing;
    }

    /// @brief Sets the spacing added after each character, a CSS length; ignored if it isn't one, or uses
    /// viewport, container or line-height units.
    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-letterspacing
    void SetLetterSpacing(DOMStringView) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fontkerning
    KRYS_NODISCARD CanvasFontKerning FontKerning() const noexcept
    {
      return GetState().FontKerning;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fontkerning
    void SetFontKerning(CanvasFontKerning) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fontstretch
    KRYS_NODISCARD CanvasFontStretch FontStretch() const noexcept
    {
      return GetState().FontStretch;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fontstretch
    void SetFontStretch(CanvasFontStretch) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fontvariantcaps
    KRYS_NODISCARD CanvasFontVariantCaps FontVariantCaps() const noexcept
    {
      return GetState().FontVariantCaps;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-fontvariantcaps
    void SetFontVariantCaps(CanvasFontVariantCaps) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-textrendering
    KRYS_NODISCARD CanvasTextRendering TextRendering() const noexcept
    {
      return GetState().TextRendering;
    }

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-textrendering
    void SetTextRendering(CanvasTextRendering) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-wordspacing
    KRYS_NODISCARD const DOMString &WordSpacing() const noexcept
    {
      return GetState().WordSpacing;
    }

    /// @brief Sets the spacing added after each space, a CSS length; ignored if it isn't one, or uses
    /// viewport, container or line-height units.
    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-context-2d-wordspacing
    void SetWordSpacing(DOMStringView) noexcept;

#pragma endregion

    KRYS_NODISCARD const DOMString &FilterString() const noexcept
    {
      return GetState().FilterString;
    }

    KRYS_NODISCARD ImageSmoothingQuality GetImageSmoothingQuality() const noexcept
    {
      return GetState().ImageSmoothingQuality;
    }

    /// @brief Clears the whole canvas to transparent black, whatever the transform and clip.
    /// @note Doesn't report the canvas drawn: the draws that use it do (scripts' equivalent is `ClearRect`).
    void ClearCanvas() noexcept;

    /// @brief The state stack, with the saves not yet acted on made real.
    KRYS_NODISCARD const SmallList<State, 1> &StateStack() noexcept;

    /// @brief Whether the context draws into an accelerated buffer, whose pixels the compositor shows.
    KRYS_NODISCARD bool IsAccelerated() const noexcept;

    KRYS_NODISCARD bool IsSurfaceBufferTransparentBlack(SurfaceBuffer) const noexcept override;

    KRYS_NODISCARD RefPtr<GraphicsLayerContentsDisplayDelegate>
      LayerContentsDisplayDelegate() noexcept override;

    KRYS_NODISCARD bool HasDeferredOperations() const noexcept final;

    void FlushDeferredOperations() noexcept final;

    KRYS_NODISCARD bool NeedsPreparationForDisplay() const noexcept final;

    void PrepareForDisplay() noexcept final;

    void ClearAccumulatedDirtyRect() noexcept final;

    KRYS_NODISCARD DestinationColourSpace ColorSpace() const noexcept final;

    KRYS_NODISCARD bool WillReadFrequently() const noexcept final;

  protected:
    CanvasRenderingContext2DBase(CanvasBase &, Type, CanvasRenderingContext2DSettings &&,
                                 bool usesCSSCompatibilityParseMode) noexcept;

    KRYS_NODISCARD const State &GetState() const noexcept
    {
      return _stateStack.back();
    }

    void RealizeSaves() noexcept;

    KRYS_NODISCARD State &ModifiableState() noexcept
    {
      krys_debug_assert(!_unrealizedSaveCount || _stateStack.size() >= MaxSaveCount);
      return _stateStack.back();
    }

    KRYS_NODISCARD GraphicsContext *DrawingContext() const noexcept;

    KRYS_NODISCARD GraphicsContext *EffectiveDrawingContext() const noexcept;

    KRYS_NODISCARD virtual GraphicsContext *ExistingDrawingContext() const noexcept;

    /// @brief @p filterString parsed as a filter for this context; empty if it isn't one or filters aren't
    /// supported.
    KRYS_NODISCARD virtual Maybe<css::computed::Filter>
      SetFilterStringWithoutUpdatingStyle(DOMStringView) noexcept
    {
      return null;
    }

    /// @brief The filter that applies the state's filter to what's drawn within @p bounds; none if none can.
    KRYS_NODISCARD virtual Maybe<FilterChain> CreateFilter(const RectF &) const noexcept;

    /// @brief How far the state's filter reaches outside @p bounds.
    KRYS_NODISCARD virtual IntOutsets CalculateFilterOutsets(const RectF &) const noexcept
    {
      return {};
    }

    KRYS_NODISCARD virtual AffineTransform BaseTransform() const noexcept;

    constexpr static EnumSet<DidDrawOption> DefaultDidDrawOptions() noexcept
    {
      return {DidDrawOption::ApplyTransform, DidDrawOption::ApplyShadow, DidDrawOption::ApplyClip,
              DidDrawOption::ApplyPostProcessing};
    }

    constexpr static EnumSet<DidDrawOption> DefaultDidDrawOptionsWithoutPostProcessing() noexcept
    {
      return {DidDrawOption::ApplyTransform, DidDrawOption::ApplyShadow, DidDrawOption::ApplyClip};
    }

    void DidDraw(Maybe<RectF>, EnumSet<DidDrawOption> = DefaultDidDrawOptions()) noexcept;

    void DidDrawEntireCanvas(EnumSet<DidDrawOption> options = DefaultDidDrawOptions()) noexcept;

    void DidDraw(bool entireCanvas, const RectF &, EnumSet<DidDrawOption> = DefaultDidDrawOptions()) noexcept;

    template <typename TRectProvider>
    void DidDraw(bool entireCanvas, const TRectProvider &,
                 EnumSet<DidDrawOption> = DefaultDidDrawOptions()) noexcept;

    KRYS_NODISCARD bool UsesCSSCompatibilityParseMode() const noexcept
    {
      return _usesCSSCompatibilityParseMode;
    }

    void UpdateStateTransform(const AffineTransform &) noexcept;

    KRYS_NODISCARD bool CanDrawText(double x, double y, bool fill, Maybe<double> maxWidth = null) noexcept;

    void DrawTextUnchecked(const TextRun &, double x, double y, bool fill,
                           Maybe<double> maxWidth = null) noexcept;

    KRYS_NODISCARD Ref<TextMetrics> MeasureTextInternal(const TextRun &) noexcept;

    /// @brief @p text with its space characters (tab, line feed, line tabulation, form feed and carriage
    /// return) replaced with U+0020 SPACE, as text preparation does.
    KRYS_NODISCARD static DOMString NormalizeSpaces(DOMStringView text) noexcept;

    /// @brief Sets the font kerning, rendering mode and locale of @p fontDescription from the text drawing
    /// styles, and its width and caps too when @p includeFontLonghands is true.
    void ApplyTextDrawingStyles(FontCascadeDescription &fontDescription,
                                bool includeFontLonghands = true) const noexcept;

    /// @brief Sets the font stretch and caps styles from @p fontDescription, the font just set.
    void TakeFontLonghands(const FontCascadeDescription &fontDescription) noexcept;

    /// @brief The language `lang`'s `inherit` stands for; empty unless the context's canvas gives one.
    KRYS_NODISCARD virtual StringAtom InheritedLanguage() const noexcept;

    // The relationship between FontCascade and CanvasRenderingContext2D::FontProxy must hold certain
    // invariants. Therefore, all font operations must pass through the proxy.
    KRYS_NODISCARD virtual const FontProxy *GetFontProxy() noexcept
    {
      return nullptr;
    }

  private:
    KRYS_NODISCARD PointF TextOffset(float width, text::TextDirection) noexcept;

    /// @brief Resolves the font again with the text drawing styles, if one is set.
    void UpdateFontForTextDrawingStyles() noexcept;

    void ApplyLineDash() const noexcept;

    void SetShadow(const SizeF &offset, float blur, const Colour &) noexcept;

    void ApplyShadow() noexcept;

    KRYS_NODISCARD bool ShouldDrawShadows() const noexcept;

    KRYS_NODISCARD bool IsEntireBackingStoreDirty() const noexcept;

    KRYS_NODISCARD RectF BackingStoreBounds() const noexcept
    {
      return RectF {{}, SizeF {GetCanvasBase().Size()}};
    }

    void UnwindStateStack() noexcept;

    void RealizeSavesLoop() noexcept;

    void SetStrokeColorImpl(Colour &&color, DOMString unparsedColor = {}) noexcept;

    void SetFillColorImpl(Colour &&color, DOMString unparsedColor = {}) noexcept;

    void BeginCompositeLayer() noexcept;

    void EndCompositeLayer() noexcept;

    void FillInternal(const Path &, CanvasFillRule) noexcept;

    void StrokeInternal(const Path &) noexcept;

    void ClipInternal(const Path &, CanvasFillRule) noexcept;

    KRYS_NODISCARD bool IsPointInPathInternal(const Path &, double x, double y, CanvasFillRule) noexcept;

    KRYS_NODISCARD bool IsPointInStrokeInternal(const Path &, double x, double y) noexcept;

    KRYS_NODISCARD bool RectContainsCanvas(const RectF &) const noexcept;

    KRYS_NODISCARD Path TransformAreaToDevice(const Path &) const noexcept;

    KRYS_NODISCARD Path TransformAreaToDevice(const RectF &) const noexcept;

    KRYS_NODISCARD RectI CalculateCompositingBufferRect(const RectF &area, SizeI *croppedOffset) noexcept;

    void CompositeBuffer(ImageBuffer &, const RectI &bufferRect, CompositeOperator) noexcept;

    template <typename T>
    void FullCanvasCompositedDrawImage(T &image, const RectF &dest, const RectF &src,
                                       CompositeOperator) noexcept;

    KRYS_NODISCARD static ExceptionOr<RefPtr<CanvasPattern>>
      CreatePattern(CachedImage &, RenderElement *, bool repeatX, bool repeatY) noexcept;

    KRYS_NODISCARD ExceptionOr<RefPtr<CanvasPattern>> CreatePattern(HTMLImageElement &, bool repeatX,
                                                                    bool repeatY) noexcept;

    KRYS_NODISCARD ExceptionOr<RefPtr<CanvasPattern>> CreatePattern(SVGImageElement &, bool repeatX,
                                                                    bool repeatY) noexcept;

    KRYS_NODISCARD static ExceptionOr<RefPtr<CanvasPattern>> CreatePattern(CanvasBase &, bool repeatX,
                                                                           bool repeatY) noexcept;

    ExceptionOr<void> DrawImage(HTMLImageElement &, const RectF &srcRect, const RectF &dstRect) noexcept;

    ExceptionOr<void> DrawImage(HTMLImageElement &, const RectF &srcRect, const RectF &dstRect,
                                const CompositeOperator &, const BlendMode &) noexcept;

    ExceptionOr<void> DrawImage(SVGImageElement &, const RectF &srcRect, const RectF &dstRect) noexcept;

    ExceptionOr<void> DrawImage(SVGImageElement &, const RectF &srcRect, const RectF &dstRect,
                                const CompositeOperator &, const BlendMode &) noexcept;

    ExceptionOr<void> DrawImage(CanvasBase &, const RectF &srcRect, const RectF &dstRect) noexcept;

    ExceptionOr<void>
      DrawImage(Document &, CachedImage &, const RenderObject *, const RectF &imageRect, const RectF &srcRect,
                const RectF &dstRect, const CompositeOperator &, const BlendMode &,
                img::ImageOrientation = img::ImageOrientation::Orientation::FromImage) noexcept;

    /// @brief Keeps @p imageData's pixels, premultiplied, when they're put over the whole canvas, so that
    /// reading them back soon after needn't read the buffer; null if they aren't.
    RefPtr<PixelBuffer> CacheImageDataIfPossible(const ImageData &imageData, const RectI &sourceRect,
                                                 const PointI &destinationPosition) noexcept;

    KRYS_NODISCARD RefPtr<ImageData> MakeImageDataIfContentsCached(const RectI &sourceRect,
                                                                   PredefinedColorSpace) const noexcept;

    void EvictCachedImageData() noexcept;

    KRYS_NODISCARD RectF InflatedStrokeRect(const RectF &) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_CANVAS_RENDERING_CONTEXT(krys::web::html::CanvasRenderingContext2DBase, Is2d())
