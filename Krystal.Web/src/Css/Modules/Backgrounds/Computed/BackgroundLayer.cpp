/*
 * Copyright (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2004, 2005, 2006, 2007, 2008, 2014 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Backgrounds/Computed/BackgroundLayer.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"

namespace krys::web::css::computed
{
  bool BackgroundLayer::HasOpaqueImage(const RenderElement &renderer) const noexcept
  {
    auto image = _image.TryStyleImage();
    if (!image)
    {
      return false;
    }

    if (GetComposite() == CompositeOperator::Clear || GetComposite() == CompositeOperator::Copy)
    {
      return true;
    }

    return GetBlendMode() == BlendMode::Normal && GetComposite() == CompositeOperator::SourceOver
           && image->KnownToBeOpaque(renderer);
  }

  BackgroundLayer::BackgroundLayer() noexcept
      : _image(BackgroundLayer::InitialImage()), _positionX(BackgroundLayer::InitialPositionX()),
        _positionY(BackgroundLayer::InitialPositionY()), _size(BackgroundLayer::InitialSize()),
        _repeat(BackgroundLayer::InitialRepeat()),
        _attachment(static_cast<uint8>(BackgroundLayer::InitialAttachment())),
        _clip(static_cast<uint8>(BackgroundLayer::InitialClip())),
        _origin(static_cast<uint8>(BackgroundLayer::InitialOrigin())),
        _blendMode(static_cast<uint8>(BackgroundLayer::InitialBlendMode())),
        _clipMax(static_cast<uint8>(BackgroundLayer::InitialClip()))
  {
  }

  BackgroundLayer::BackgroundLayer(css::computed::ImageOrNone &&image) noexcept : BackgroundLayer {}
  {
    SetImage(krys::move(image));
  }

  BackgroundLayer::BackgroundLayer(css::keywords::None keyword) noexcept
      : BackgroundLayer {css::computed::ImageOrNone {keyword}}
  {
  }

  BackgroundLayer::BackgroundLayer(RefPtr<StyleImage> &&image) noexcept
      : BackgroundLayer {css::computed::ImageOrNone {krys::move(image)}}
  {
  }

  bool BackgroundLayer::operator==(const BackgroundLayer &other) const noexcept
  {
    // NOTE: Default operator== is not used due to exclusion of _clipMax.
    return style::AllOfCoordinatedValueListProperties<BackgroundLayer>(
      [this, &other]<auto propertyID>()
      {
        using PropertyAccessor = style::CoordinatedValueListPropertyConstAccessor<propertyID>;
        return PropertyAccessor {*this} == PropertyAccessor {other};
      });
  }
}

namespace krys::web::style
{
  // MARK: - Blending
  bool Blending<css::computed::BackgroundLayer>::CanBlend(const css::computed::BackgroundLayer &a,
                                                          const css::computed::BackgroundLayer &b) noexcept
  {
    return a.GetSize().HasSameType(b.GetSize());
  }
}
