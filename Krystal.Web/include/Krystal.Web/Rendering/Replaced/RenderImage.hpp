/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2006 Allan Sandfeld Jensen (kde@carewolf.com)
 *           (C) 2006 Samuel Weinig (sam.weinig@gmail.com)
 * Copyright (C) 2004, 2005, 2006, 2007, 2009, 2010, 2011 Apple Inc. All rights reserved.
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
 *
 */

#pragma once

#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImageResource.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderReplaced.hpp"

namespace krys::web
{
  class HTMLAreaElement;
  class HTMLMapElement;
  enum class ImageDrawResult : uint8;
  class StyleImage;

  enum class ImageSizeChangeType : bool
  {
    None,
    ForAltText,
  };

  /// @brief The renderer of an image: an `<img>`, or generated content (`content: url(...)`).
  // FIXME: Shadow content (controls), selection geometry, the broken image icon, and whether the foreground
  // is known to be opaque. (There are no image overlays; see DIFFERENCES.md.)
  class RenderImage : public RenderReplaced
  {
    KRYS_NON_COPY_MOVABLE(RenderImage);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderImage);

  private:
    // Text to display as long as the image isn't available.
    utf8_string _altText;
    // Whether the alt text is an attribute's (`alt` or `title`), rather than the `content` property's.
    bool _altTextIsFromAttribute {false};
    UniquePtr<RenderImageResource> _imageResource;

    /// @brief The image that the box layout was last told of, and its natural size, if it had loaded.
    struct LoadedImage
    {
      WrappedImagePtr Image;
      LayoutSize Size;

      KRYS_NODISCARD bool operator==(const LoadedImage &) const noexcept = default;
    };

    Maybe<LoadedImage> _lastLoaded;

    bool _needsToSetSizeForAltText {false};
    bool _isGeneratedContent {false};
    float _imageDevicePixelRatio {1};

  public:
    RenderImage(Type type, Element &element, css::ComputedStyle &&style, StyleImage *styleImage = nullptr,
                float imageDevicePixelRatio = 1.0f) noexcept;

    RenderImage(Type type, Document &document, css::ComputedStyle &&style,
                StyleImage *styleImage = nullptr) noexcept;

    ~RenderImage() noexcept override;

    KRYS_NODISCARD RenderImageResource &ImageResource() noexcept
    {
      return *_imageResource;
    }

    KRYS_NODISCARD const RenderImageResource &ImageResource() const noexcept
    {
      return *_imageResource;
    }

    KRYS_NODISCARD CachedImage *GetCachedImage() const noexcept
    {
      return ImageResource().GetCachedImage();
    }

    ImageSizeChangeType SetImageSizeForAltText(CachedImage *newImage = nullptr) noexcept;

    void UpdateAltText() noexcept;

    /// @brief Updates the alt text, and sizes the box for it if there's no image to show.
    void UpdateForAltText() noexcept;

    void SetIsGeneratedContent(bool generated = true) noexcept
    {
      _isGeneratedContent = generated;
    }

    KRYS_NODISCARD bool IsGeneratedContent() const noexcept
    {
      return _isGeneratedContent;
    }

    KRYS_NODISCARD const utf8_string &AltText() const noexcept
    {
      return _altText;
    }

    void SetAltText(utf8_string altText) noexcept
    {
      _altText = krys::move(altText);
    }

    void SetImageDevicePixelRatio(float factor) noexcept;

    KRYS_NODISCARD float ImageDevicePixelRatio() const noexcept
    {
      return _imageDevicePixelRatio;
    }

    KRYS_NODISCARD bool IsShowingMissingOrImageError() const noexcept;

    KRYS_NODISCARD bool IsShowingAltText() const noexcept;

    KRYS_NODISCARD virtual bool ShouldDisplayBrokenImageIcon() const noexcept;

    /// @brief Repaints the focus ring of @p element, an area of the image's map, as it gains or loses focus.
    void AreaElementFocusChanged(HTMLAreaElement &element) noexcept;

    /// @brief The image map the image uses, if any.
    KRYS_NODISCARD HTMLMapElement *ImageMap() const noexcept;

    KRYS_NODISCARD bool ShouldRespectZeroIntrinsicWidth() const noexcept override;

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderImage";
    }

  protected:
    void WillBeDestroyed() noexcept override;

    KRYS_NODISCARD bool ShouldInvalidatePreferredWidths() const noexcept final;

    KRYS_NODISCARD RenderBox *EmbeddedContentBox() const noexcept final;

    KRYS_NODISCARD SizeF ComputeIntrinsicSize() const noexcept final;

    KRYS_NODISCARD SizeF PreferredAspectRatio() const noexcept final;

    void StyleWillChange(css::StyleDifference diff, const css::ComputedStyle &newStyle) noexcept override;

    void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept override;

    void ImageChanged(WrappedImagePtr newImage, const RectI *rect = nullptr) noexcept override;

    ImageDrawResult PaintIntoRect(PaintInfo &paintInfo, const RectF &rect) noexcept;

    void Layout() noexcept override;

    void IntrinsicSizeChanged() noexcept override
    {
      ImageChanged(ImageResource().ImagePtr());
    }

  private:
    KRYS_NODISCARD bool CanHaveChildren() const noexcept override
    {
      return false;
    }

    void Paint(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept override;

    void PaintReplaced(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept override;

    void PaintAreaElementFocusRing(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept;

    bool NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                     const HitTestLocation &locationInContainer, const LayoutPoint &accumulatedOffset,
                     HitTestAction action) noexcept override;

    void PaintIncompleteImageOutline(PaintInfo &paintInfo, LayoutPoint paintOffset,
                                     LayoutUnit borderWidth) const noexcept;

    KRYS_NODISCARD LayoutUnit MinimumReplacedHeight() const noexcept override;

    void NotifyFinished(CachedResource &newImage) noexcept final;

    KRYS_NODISCARD SizeI ImageSizeForError(CachedImage *newImage) const noexcept;

    void RepaintOrMarkForLayout(ImageSizeChangeType imageSizeChange, const RectI *rect = nullptr) noexcept;

    void UpdateIntrinsicSizeIfNeeded(const LayoutSize &newSize) noexcept;

    // Update the size of the image to be rendered. Object-fit may cause this to be different from the CSS
    // box's content rect.
    void UpdateInnerContentRect() noexcept;

    KRYS_NODISCARD LayoutUnit
      ComputeReplacedLogicalWidth(ShouldComputePreferred shouldComputePreferred =
                                    ShouldComputePreferred::ComputeActual) const noexcept override;

    KRYS_NODISCARD LayoutUnit
      ComputeReplacedLogicalHeight(Maybe<LayoutUnit> estimatedUsedWidth = null) const noexcept override;

    KRYS_NODISCARD bool ShouldCollapseToEmpty() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderImage)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderImage();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
