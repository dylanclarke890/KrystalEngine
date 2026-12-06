/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"

namespace krys::web::css::specified
{
  struct Image;
}

namespace krys::web
{
  class CachedImage;
  class CachedResourceLoader;
  class GraphicsContext;
  class RenderElement;
  class RenderStyle;
  struct ResourceLoaderOptions;

  /// @brief An opaque pointer identifying the image data behind a style image.
  using WrappedImagePtr = const void *;

  /// @brief The computed value of an `<image>`.
  /// @note Sizing against a renderer and drawing default to an image of no size that draws nothing, for the
  /// images that don't draw yet.
  class StyleImage : public RefCounted<StyleImage>, public CanMakeWeakPtr<StyleImage>
  {
  protected:
    enum class Type : uint8
    {
      CachedImage,
      CursorImage,
      ImageSet,
      FilterImage,
      CrossfadeImage,
      GradientImage,
      InvalidImage,
    };

  private:
    Type _type;

  public:
    virtual ~StyleImage() noexcept = default;

    KRYS_NODISCARD bool operator==(const StyleImage &other) const noexcept
    {
      return Equals(other);
    }

    KRYS_NODISCARD virtual bool Equals(const StyleImage &other) const noexcept = 0;

    // Computed Style representation.
    /// @brief The image as a specified value, for its computed value.
    KRYS_NODISCARD virtual css::specified::Image ToSpecified(const RenderStyle &) const noexcept = 0;

    /// @brief The computed value: by default the typed value of `ToSpecified`.
    KRYS_NODISCARD virtual Ref<css::Value> ComputedStyleValue(const RenderStyle &) const noexcept;

    // Opaque representation.
    KRYS_NODISCARD virtual WrappedImagePtr Data() const noexcept = 0;

    // Loading.
    KRYS_NODISCARD virtual bool IsPending() const noexcept = 0;

    virtual void Load(CachedResourceLoader &, const ResourceLoaderOptions &) noexcept = 0;

    KRYS_NODISCARD virtual bool ErrorOccurred() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool UsesDataProtocol() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool HasImage() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual css::computed::Url Url() const noexcept
    {
      return {};
    }

    // Clients.
    virtual void AddClient(RenderElement &) noexcept = 0;

    virtual void RemoveClient(RenderElement &) noexcept = 0;

    KRYS_NODISCARD virtual bool HasClient(RenderElement &) const noexcept = 0;

    // Size / scale.
    KRYS_NODISCARD virtual bool UsesImageContainerSize() const noexcept = 0;

    KRYS_NODISCARD virtual bool ImageHasRelativeWidth() const noexcept = 0;

    KRYS_NODISCARD virtual bool ImageHasRelativeHeight() const noexcept = 0;

    KRYS_NODISCARD virtual float ImageScaleFactor() const noexcept
    {
      return 1;
    }

    KRYS_NODISCARD virtual bool ImageHasNaturalDimensions() const noexcept
    {
      return true;
    }

    KRYS_NODISCARD virtual bool IsLoaded(const RenderElement *) const noexcept
    {
      return true;
    }

    KRYS_NODISCARD virtual SizeF ImageSize(const RenderElement *, float /* multiplier */) const noexcept
    {
      return {};
    }

    virtual void ComputeIntrinsicDimensions(const RenderElement *, float &intrinsicWidth,
                                            float &intrinsicHeight, SizeF &intrinsicRatio) noexcept
    {
      intrinsicWidth = 0;
      intrinsicHeight = 0;
      intrinsicRatio = {};
    }

    // Image.
    KRYS_NODISCARD virtual RefPtr<Image> GetImage(const RenderElement *, const SizeF &,
                                                  const GraphicsContext & /* destinationContext */,
                                                  bool /* isForFirstLine */ = false) const noexcept
    {
      return nullptr;
    }

    KRYS_NODISCARD virtual StyleImage *SelectedImage() noexcept
    {
      return this;
    }

    KRYS_NODISCARD virtual const StyleImage *SelectedImage() const noexcept
    {
      return this;
    }

    KRYS_NODISCARD virtual CachedImage *GetCachedImage() const noexcept
    {
      return nullptr;
    }

    // Rendering.
    KRYS_NODISCARD virtual bool CanRender(const RenderElement *, float /* multiplier */) const noexcept
    {
      return true;
    }

    virtual void SetContainerContextForRenderer(const RenderElement &, const SizeF &, float) noexcept
    {
    }

    KRYS_NODISCARD virtual bool KnownToBeOpaque(const RenderElement &) const noexcept
    {
      return false;
    }

    // Derived type.
    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsCachedImage() const noexcept
    {
      return _type == Type::CachedImage;
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsCursorImage() const noexcept
    {
      return _type == Type::CursorImage;
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsImageSet() const noexcept
    {
      return _type == Type::ImageSet;
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsGeneratedImage() const noexcept
    {
      return IsFilterImage() || IsCrossfadeImage() || IsGradientImage() || IsInvalidImage();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsFilterImage() const noexcept
    {
      return _type == Type::FilterImage;
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsCrossfadeImage() const noexcept
    {
      return _type == Type::CrossfadeImage;
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsGradientImage() const noexcept
    {
      return _type == Type::GradientImage;
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsInvalidImage() const noexcept
    {
      return _type == Type::InvalidImage;
    }

    KRYS_NODISCARD bool HasCachedImage() const noexcept
    {
      return _type == Type::CachedImage || SelectedImage()->IsCachedImage();
    }

  protected:
    explicit StyleImage(Type type) noexcept : _type {type}
    {
    }
  };
}

#define KRYS_SPECIALIZE_TYPE_TRAITS_STYLE_IMAGE(ToClassName, predicate)                                      \
  KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::ToClassName)                                             \
    KRYS_NODISCARD static bool IsType(const krys::web::StyleImage &image) noexcept                           \
    {                                                                                                        \
      return image.predicate();                                                                              \
    }                                                                                                        \
  KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
