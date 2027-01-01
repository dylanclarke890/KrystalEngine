/*
 * Copyright (C) 2013 Google Inc. All rights reserved.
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
 */

#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"

namespace krys::web
{
  SVGImageForContainer::SVGImageForContainer(SVGImage *image, const SizeF &containerSize, float containerZoom,
                                             net::Url initialFragmentUrl,
                                             Maybe<svg::PreserveAspectRatio> preserveAspectRatio) noexcept
      : _image(CreateWeakPtr(image)), _containerSize(containerSize), _containerZoom(containerZoom),
        _initialFragmentUrl(krys::move(initialFragmentUrl)), _preserveAspectRatio(preserveAspectRatio)
  {
  }

  SizeF SVGImageForContainer::Size(img::ImageOrientation) const noexcept
  {
    SizeF scaledContainerSize(_containerSize);
    scaledContainerSize.Scale(_containerZoom);
    return SizeF(RoundedSizeI(scaledContainerSize));
  }

  ImageNaturalDimensions SVGImageForContainer::NaturalDimensions() const noexcept
  {
    return _image->NaturalDimensionsFor(_initialFragmentUrl);
  }

  ImageDrawResult SVGImageForContainer::Draw(GraphicsContext &context, const RectF &dstRect,
                                             const RectF &srcRect, ImagePaintingOptions options) noexcept
  {
    RefPtr<SVGImage> image = ShareRefPtr(_image.get());
    return image->DrawForContainer(context, _containerSize, _containerZoom, _initialFragmentUrl,
                                   _preserveAspectRatio, dstRect, srcRect, options);
  }

  void SVGImageForContainer::DrawPattern(GraphicsContext &context, const RectF &dstRect, const RectF &srcRect,
                                         const AffineTransform &patternTransform, const PointF &phase,
                                         const SizeF &spacing, ImagePaintingOptions options) noexcept
  {
    RefPtr<SVGImage> image = ShareRefPtr(_image.get());
    image->DrawPatternForContainer(context, _containerSize, _containerZoom, _initialFragmentUrl,
                                   _preserveAspectRatio, srcRect, patternTransform, phase, spacing, dstRect,
                                   options);
  }

  RefPtr<NativeImage> SVGImageForContainer::CurrentNativeImage() noexcept
  {
    RefPtr<SVGImage> image = ShareRefPtr(_image.get());
    return image->CurrentNativeImage();
  }
}
