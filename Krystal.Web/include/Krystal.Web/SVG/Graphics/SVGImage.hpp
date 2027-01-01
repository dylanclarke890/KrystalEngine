/*
 * Copyright (C) 2006 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2009-2025 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"

namespace krys::web
{
  class Element;
  class Frame;
  class FrameView;
  class RenderBox;
  class SVGImageWebClient;
  class SVGImageForContainer;
  class SVGSvgElement;

  /// @brief An image drawn from an SVG file: the file is a document in a page of its own, laid out at the
  /// size it's drawn at.
  class SVGImage final : public Image
  {
    friend class SVGImageWebClient;
    friend class SVGImageForContainer;

  private:
    RefPtr<Frame> _frame;
    Timer _startAnimationTimer;
    SizeF _intrinsicSize;

  public:
    KRYS_NODISCARD static Ref<SVGImage> Create(ImageObserver *observer) noexcept
    {
      return AdoptRef(*new SVGImage(observer));
    }

    ~SVGImage() noexcept override;

    KRYS_NODISCARD RenderBox *EmbeddedContentBox() const noexcept;

    KRYS_NODISCARD web::FrameView *FrameView() const noexcept;

    KRYS_NODISCARD bool IsSVGImage() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD SizeF
      Size(img::ImageOrientation = img::ImageOrientation::Orientation::FromImage) const noexcept final
    {
      return _intrinsicSize;
    }

    KRYS_NODISCARD bool RenderingTaintsOrigin() const noexcept final;

    KRYS_NODISCARD bool HasRelativeWidth() const noexcept final;

    KRYS_NODISCARD bool HasRelativeHeight() const noexcept final;

    // Start the animation from the beginning.
    void StartAnimation() noexcept final;

    // Resume the animation from where it was last stopped.
    void ResumeAnimation() noexcept;

    void StopAnimation() noexcept final;

    void ResetAnimation() noexcept final;

    KRYS_NODISCARD bool IsAnimating() const noexcept final;

    void ScheduleStartAnimation() noexcept;

    KRYS_NODISCARD Frame *InternalFrame() noexcept
    {
      return _frame.get();
    }

    KRYS_NODISCARD RefPtr<SVGSvgElement> RootElement() const noexcept;

    KRYS_NODISCARD ImageNaturalDimensions NaturalDimensions() const noexcept final;

    /// @brief Its natural dimensions showing the view that @p url's fragment names, if it names one.
    KRYS_NODISCARD ImageNaturalDimensions NaturalDimensionsFor(const net::Url &url) noexcept;

    /// @brief The view box of the view that @p url's fragment names, or of the whole image if it names none:
    /// empty if it has none, and neither a width and a height.
    KRYS_NODISCARD RectF ViewBoxFor(const net::Url &url) noexcept;

  private:
    explicit SVGImage(ImageObserver *) noexcept;

    void StartAnimationTimerFired() noexcept;

    KRYS_NODISCARD utf8_string FilenameExtension() const noexcept final;

    void SetContainerSize(const SizeF &) noexcept final;

    KRYS_NODISCARD SizeI ContainerSize() const noexcept;

    KRYS_NODISCARD bool UsesContainerSize() const noexcept final
    {
      return true;
    }

    img::EncodedDataStatus DataChanged(bool allDataReceived) noexcept final;

    // FIXME: Implement this to be less conservative.
    KRYS_NODISCARD bool CurrentFrameKnownToBeOpaque() const noexcept final
    {
      return false;
    }

    KRYS_NODISCARD bool CurrentFrameIsComplete() const noexcept final
    {
      return static_cast<bool>(_frame);
    }

    ImageDrawResult Draw(GraphicsContext &, const RectF &destination, const RectF &source,
                         ImagePaintingOptions = {}) noexcept final;

    ImageDrawResult DrawForContainer(GraphicsContext &, SizeF containerSize, float containerZoom,
                                     const net::Url &initialFragmentUrl,
                                     const Maybe<svg::PreserveAspectRatio> &preserveAspectRatio,
                                     const RectF &dstRect, const RectF &srcRect,
                                     ImagePaintingOptions = {}) noexcept;

    void DrawPatternForContainer(GraphicsContext &, const SizeF &containerSize, float containerZoom,
                                 const net::Url &initialFragmentUrl,
                                 const Maybe<svg::PreserveAspectRatio> &preserveAspectRatio,
                                 const RectF &srcRect, const AffineTransform &, const PointF &phase,
                                 const SizeF &spacing, const RectF &, ImagePaintingOptions = {}) noexcept;
  };
}

namespace krys::web::svg
{
  /// @brief Whether @p element is in an SVG image's document.
  KRYS_NODISCARD bool IsInSVGImage(const Element *element) noexcept;
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGImage)
  KRYS_NODISCARD static bool IsType(const krys::web::Image &image) noexcept
  {
    return image.IsSVGImage();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
