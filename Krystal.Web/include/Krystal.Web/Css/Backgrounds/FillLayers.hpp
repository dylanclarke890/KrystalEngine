/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003, 2005, 2006, 2007, 2008, 2014 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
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

#pragma once

#include "Krystal.Web/Css/Backgrounds/Computed/BackgroundSize.hpp"
#include "Krystal.Web/Css/Backgrounds/Computed/FillBox.hpp"
#include "Krystal.Web/Css/Backgrounds/Computed/RepeatStyle.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/Css/Values/Computed/CoordinatedValueList.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include <ranges>

namespace krys::web
{
  class RenderElement;
}

namespace krys::web::style
{
  // Utilities for working with the BackgroundLayers and MaskLayers types.
  // FIXME: `hasHDRContent`, once there's HDR.

  template <typename T>
  concept FillLayer = CoordinatedValueListValue<T> && requires(T value) {
    { value.GetImage() } -> std::same_as<const css::computed::ImageOrNone &>;
    { value.HasImage() } -> std::same_as<bool>;
    { value.GetSize() } -> std::same_as<const css::computed::BackgroundSize &>;
    { value.GetAttachment() } -> std::same_as<css::computed::FillAttachment>;
    { value.GetClip() } -> std::same_as<css::computed::FillBox>;
    { value.SetClipMax(std::declval<css::computed::FillBox>()) };
  };

  template <FillLayer T>
  void ComputeClipMax(const css::computed::CoordinatedValueList<T> &list) noexcept
  {
    auto computedClipMax = css::computed::FillBox::NoClip;
    for (auto &layer : list.UsedValues() | std::views::reverse)
    {
      computedClipMax = ClipMax(computedClipMax, layer.GetClip());
      layer.SetClipMax(computedClipMax);
    }
  }

  template <FillLayer T>
  KRYS_NODISCARD bool ImagesAreLoaded(const css::computed::CoordinatedValueList<T> &list,
                                      const RenderElement &renderer) noexcept
  {
    return std::ranges::all_of(list.UsedValues(),
                               [&renderer](auto &layer)
                               {
                                 auto image = layer.GetImage().TryStyleImage();
                                 return !image || image->IsLoaded(&renderer);
                               });
  }

  template <FillLayer T>
  KRYS_NODISCARD bool HasImageInAnyLayer(const css::computed::CoordinatedValueList<T> &list) noexcept
  {
    return std::ranges::any_of(list.UsedValues(), [](auto &layer) { return layer.HasImage(); });
  }

  template <FillLayer T>
  KRYS_NODISCARD bool HasImageWithAttachment(const css::computed::CoordinatedValueList<T> &list,
                                             css::computed::FillAttachment attachment) noexcept
  {
    return std::ranges::any_of(list.UsedValues(), [&attachment](auto &layer)
                               { return layer.HasImage() && layer.GetAttachment() == attachment; });
  }

  template <FillLayer T>
  KRYS_NODISCARD bool HasEntirelyFixedBackground(const css::computed::CoordinatedValueList<T> &list) noexcept
  {
    return std::ranges::all_of(
      list.UsedValues(),
      [](auto &layer)
      {
        return layer.HasImage() && layer.GetAttachment() == css::computed::FillAttachment::FixedBackground;
      });
  }

  template <FillLayer T>
  KRYS_NODISCARD bool HasAnyBackgroundClipText(const css::computed::CoordinatedValueList<T> &list) noexcept
  {
    return std::ranges::any_of(list.UsedValues(),
                               [](auto &layer) { return layer.GetClip() == css::computed::FillBox::Text; });
  }

  template <FillLayer T>
  KRYS_NODISCARD RefPtr<StyleImage> FindLayerUsedImage(const css::computed::CoordinatedValueList<T> &list,
                                                       WrappedImagePtr image, bool &isNonEmpty) noexcept
  {
    for (auto &layer : list.UsedValues())
    {
      auto layerImage = layer.GetImage().TryStyleImage();
      if (!layerImage || layerImage->Data() != image)
      {
        continue;
      }

      // FIXME: This really needs to compute the tile rect with BackgroundPainter::calculateFillTileSize().
      isNonEmpty = krys::SwitchOn(
        layer.GetSize(), [&](const css::keywords::Cover &) { return false; },
        [&](const css::keywords::Contain &) { return false; },
        [&](const css::computed::BackgroundSize::LengthSize &size)
        {
          auto isAutoOrKnownNonZero = [](auto &length)
          {
            return krys::SwitchOn(
              length, [](const css::computed::BackgroundSizeLength::Fixed &fixed) { return !fixed.IsZero(); },
              [](const css::computed::BackgroundSizeLength::Percentage &percentage)
              { return !percentage.IsZero(); }, [](const css::computed::BackgroundSizeLength::Calc &)
              { return false; }, [](const css::keywords::Auto &) { return true; });
          };
          return isAutoOrKnownNonZero(size->Width()) && isAutoOrKnownNonZero(size->Height());
        });
      return layerImage;
    }

    isNonEmpty = false;
    return nullptr;
  }
}
