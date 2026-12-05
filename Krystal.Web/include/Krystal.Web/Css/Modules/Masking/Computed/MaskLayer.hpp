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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Computed/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Computed/RepeatStyle.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/MaskMode.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/CoordinatedValueListValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Position.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include <tuple>

namespace krys::web
{
  class RenderElement;
}

namespace krys::web::css::computed
{
  // macro(ownerType, property, type, lowercaseName, uppercaseName)

  // clang-format off
#define KRYS_FOR_EACH_MASK_LAYER_REFERENCE(macro)                                \
  macro(css::computed::MaskLayer, MaskImage, css::computed::ImageOrNone, image, Image)                         \
  macro(css::computed::MaskLayer, InternalMaskPositionX, css::computed::PositionX, positionX, PositionX)         \
  macro(css::computed::MaskLayer, InternalMaskPositionY, css::computed::PositionY, positionY, PositionY)         \
  macro(css::computed::MaskLayer, MaskSize, css::computed::BackgroundSize, size, Size)                         \
  macro(css::computed::MaskLayer, MaskRepeat, css::computed::RepeatStyle, repeat, Repeat)

#define KRYS_FOR_EACH_MASK_LAYER_ENUM(macro)                                     \
  macro(css::computed::MaskLayer, MaskClip, css::computed::FillBox, clip, Clip)                                \
  macro(css::computed::MaskLayer, MaskOrigin, css::computed::FillBox, origin, Origin)                          \
  macro(css::computed::MaskLayer, MaskComposite, CompositeOperator, composite, Composite)       \
  macro(css::computed::MaskLayer, MaskMode, css::computed::MaskMode, maskMode, MaskMode)

#define KRYS_FOR_EACH_MASK_LAYER_SHORTHAND(macro) \
  macro(css::computed::MaskLayer, MaskPosition, css::computed::Position, position, Position)

#define KRYS_FOR_EACH_MASK_LAYER_PROPERTY(macro) \
  KRYS_FOR_EACH_MASK_LAYER_REFERENCE(macro)      \
  KRYS_FOR_EACH_MASK_LAYER_ENUM(macro)
  // clang-format on

  /// @brief One layer of an element's mask: the `mask-*` values at one index.
  /// @note The generated `FillRepeat()` setter hides that type inside the class.
  /// FIXME: `hasOpaqueImage` (it asks the image whether it's known to be opaque).
  struct MaskLayer
  {
  private:
    css::computed::ImageOrNone _image;
    css::computed::PositionX _positionX;
    css::computed::PositionY _positionY;
    css::computed::BackgroundSize _size;
    css::computed::RepeatStyle _repeat;
    uint8 _clip : FillBoxBitWidth;
    uint8 _origin : FillBoxBitWidth;
    uint8 _composite : 4;
    uint8 _maskMode : 2;
    mutable uint8 _clipMax : FillBoxBitWidth; // maximum _clip value from this to bottom layer

    KRYS_FOR_EACH_MASK_LAYER_PROPERTY(KRYS_DECLARE_COORDINATED_VALUE_LIST_IS_SET_AND_IS_FILLED_MEMBERS)

  public:
    MaskLayer() noexcept;

    MaskLayer(css::keywords::None) noexcept;

    MaskLayer(css::computed::ImageOrNone &&) noexcept;

    MaskLayer(RefPtr<StyleImage> &&) noexcept;

    KRYS_NODISCARD const css::computed::ImageOrNone &GetImage() const noexcept
    {
      return _image;
    }

    KRYS_NODISCARD const css::computed::PositionX &GetPositionX() const noexcept
    {
      return _positionX;
    }

    KRYS_NODISCARD const css::computed::PositionY &GetPositionY() const noexcept
    {
      return _positionY;
    }

    KRYS_NODISCARD const css::computed::BackgroundSize &GetSize() const noexcept
    {
      return _size;
    }

    KRYS_NODISCARD const css::computed::RepeatStyle &GetRepeat() const noexcept
    {
      return _repeat;
    }

    KRYS_NODISCARD css::computed::FillBox GetClip() const noexcept
    {
      return static_cast<css::computed::FillBox>(_clip);
    }

    KRYS_NODISCARD css::computed::FillBox GetOrigin() const noexcept
    {
      return static_cast<css::computed::FillBox>(_origin);
    }

    KRYS_NODISCARD CompositeOperator GetComposite() const noexcept
    {
      return static_cast<CompositeOperator>(_composite);
    }

    KRYS_NODISCARD MaskMode GetMaskMode() const noexcept
    {
      return static_cast<MaskMode>(_maskMode);
    }

    KRYS_NODISCARD constexpr static css::computed::FillAttachment GetAttachment() noexcept
    {
      return css::computed::FillAttachment::ScrollBackground;
    }

    KRYS_NODISCARD constexpr static BlendMode GetBlendMode() noexcept
    {
      return BlendMode::Normal;
    }

    // https://drafts.csswg.org/css-masking-1/#the-mask-composite
    // If there is no further mask layer, the compositing operator must be ignored.
    KRYS_NODISCARD CompositeOperator CompositeForPainting(bool isLastLayer) const noexcept
    {
      if (isLastLayer)
      {
        return CompositeOperator::SourceOver;
      }
      return GetComposite();
    }

    KRYS_NODISCARD static css::computed::ImageOrNone InitialImage() noexcept
    {
      return css::keywords::None {};
    }

    KRYS_NODISCARD static css::computed::PositionX InitialPositionX() noexcept
    {
      using namespace css::literals;
      return 0_css_percentage;
    }

    KRYS_NODISCARD static css::computed::PositionY InitialPositionY() noexcept
    {
      using namespace css::literals;
      return 0_css_percentage;
    }

    KRYS_NODISCARD static css::computed::BackgroundSize InitialSize() noexcept
    {
      return css::keywords::Auto {};
    }

    KRYS_NODISCARD constexpr static css::computed::RepeatStyle InitialRepeat() noexcept
    {
      return {.Values {web::FillRepeat::Repeat, web::FillRepeat::Repeat}};
    }

    KRYS_NODISCARD constexpr static css::computed::FillBox InitialClip() noexcept
    {
      return css::computed::FillBox::BorderBox;
    }

    KRYS_NODISCARD constexpr static css::computed::FillBox InitialOrigin() noexcept
    {
      return css::computed::FillBox::BorderBox;
    }

    KRYS_NODISCARD constexpr static CompositeOperator InitialComposite() noexcept
    {
      return CompositeOperator::SourceOver;
    }

    KRYS_NODISCARD constexpr static MaskMode InitialMaskMode() noexcept
    {
      return MaskMode::MatchSource;
    }

    KRYS_NODISCARD bool HasImage() const noexcept
    {
      return _image.IsImage();
    }

    /// @brief Whether the layer has an image known to cover what it paints.
    KRYS_NODISCARD bool HasOpaqueImage(const RenderElement &) const noexcept;

    KRYS_NODISCARD bool HasRepeatXY() const noexcept
    {
      return GetRepeat() == web::FillRepeat::Repeat;
    }

    KRYS_NODISCARD bool ClipOccludesNextLayers() const noexcept
    {
      return _clip == _clipMax;
    }

    void SetClipMax(css::computed::FillBox clipMax) const noexcept
    {
      _clipMax = static_cast<uint8>(clipMax);
    }

    KRYS_NODISCARD bool operator==(const MaskLayer &) const noexcept;

    KRYS_FOR_EACH_MASK_LAYER_REFERENCE(KRYS_DECLARE_COORDINATED_VALUE_LIST_GETTER_AND_SETTERS_REFERENCE)
    KRYS_FOR_EACH_MASK_LAYER_ENUM(KRYS_DECLARE_COORDINATED_VALUE_LIST_GETTER_AND_SETTERS_ENUM)

    // Support for the `mask-position` shorthand.
    KRYS_NODISCARD static css::computed::Position InitialPosition() noexcept
    {
      return {InitialPositionX(), InitialPositionY()};
    }

    KRYS_NODISCARD css::computed::Position GetPosition() const noexcept
    {
      return {_positionX, _positionY};
    }

    void SetPosition(css::computed::Position &&position) noexcept
    {
      SetPositionX(krys::move(position.X));
      SetPositionY(krys::move(position.Y));
    }

    void FillPosition(css::computed::Position &&position) noexcept
    {
      FillPositionX(krys::move(position.X));
      FillPositionY(krys::move(position.Y));
    }

    void ClearPosition() noexcept
    {
      ClearPositionX();
      ClearPositionY();
    }

    KRYS_NODISCARD bool IsPositionUnset() const noexcept
    {
      return IsPositionXUnset() && IsPositionYUnset();
    }

    KRYS_NODISCARD bool IsPositionSet() const noexcept
    {
      return IsPositionXSet() || IsPositionYSet();
    }

    KRYS_NODISCARD bool IsPositionFilled() const noexcept
    {
      return IsPositionXFilled() || IsPositionYFilled();
    }

    // CoordinatedValueList interface.
    constexpr static auto ComputedValueUsesUsedValues = true;
    constexpr static auto BaseProperty = css::PropertyNameConstant<css::PropertyId::MaskImage> {};
    constexpr static auto Properties =
      std::tuple {KRYS_FOR_EACH_MASK_LAYER_PROPERTY(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY)};

    KRYS_NODISCARD static MaskLayer Clone(const MaskLayer &other) noexcept
    {
      return other;
    }

    KRYS_NODISCARD bool IsInitial() const noexcept
    {
      return _image.IsNone();
    }

  private:
    // Needed by macros to access members.
    KRYS_NODISCARD MaskLayer &Data() noexcept
    {
      return *this;
    }

    KRYS_NODISCARD const MaskLayer &Data() const noexcept
    {
      return *this;
    }
  };
}

namespace krys::web::style
{
  KRYS_FOR_EACH_MASK_LAYER_REFERENCE(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_REFERENCE)
  KRYS_FOR_EACH_MASK_LAYER_ENUM(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_ENUM)
  KRYS_FOR_EACH_MASK_LAYER_SHORTHAND(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_SHORTHAND)

#undef KRYS_FOR_EACH_MASK_LAYER_REFERENCE
#undef KRYS_FOR_EACH_MASK_LAYER_ENUM
#undef KRYS_FOR_EACH_MASK_LAYER_SHORTHAND
#undef KRYS_FOR_EACH_MASK_LAYER_PROPERTY

  // MARK: - Blending

  template <>
  struct Blending<css::computed::MaskLayer>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::MaskLayer &,
                                        const css::computed::MaskLayer &) noexcept;
  };
}
