#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundSize.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/FillAttachment.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/FillBox.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/RepeatStyle.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Values/Computed/CoordinatedValueListValue.hpp"
#include "Krystal.Web/CSS/Values/Computed/Position.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"

namespace krys::web
{
  class RenderElement;
}

namespace krys::web::css::computed
{
  // The longhands a background layer holds, for the coordinated value list macros, as
  // macro(ownerType, property, type, lowercaseName, uppercaseName). The first are returned by reference, the
  // rest by value.

  // clang-format off
#define KRYS_BACKGROUND_LAYER_REFERENCE_PROPERTIES(macro)                                                       \
  macro(css::computed::BackgroundLayer, BackgroundImage, css::computed::ImageOrNone, image, Image)              \
  macro(css::computed::BackgroundLayer, BackgroundPositionX, css::computed::PositionX, positionX, PositionX)    \
  macro(css::computed::BackgroundLayer, BackgroundPositionY, css::computed::PositionY, positionY, PositionY)    \
  macro(css::computed::BackgroundLayer, BackgroundSize, css::computed::BackgroundSize, size, Size)              \
  macro(css::computed::BackgroundLayer, BackgroundRepeat, css::computed::RepeatStyle, repeat, Repeat)

#define KRYS_BACKGROUND_LAYER_VALUE_PROPERTIES(macro)                                                           \
  macro(css::computed::BackgroundLayer, BackgroundAttachment, css::computed::FillAttachment, attachment, Attachment) \
  macro(css::computed::BackgroundLayer, BackgroundClip, css::computed::FillBox, clip, Clip)                     \
  macro(css::computed::BackgroundLayer, BackgroundOrigin, css::computed::FillBox, origin, Origin)               \
  macro(css::computed::BackgroundLayer, BackgroundBlendMode, css::computed::MixBlendMode, blendMode, BlendMode)

#define KRYS_BACKGROUND_LAYER_PROPERTIES(macro) \
  KRYS_BACKGROUND_LAYER_REFERENCE_PROPERTIES(macro) \
  KRYS_BACKGROUND_LAYER_VALUE_PROPERTIES(macro)
  // clang-format on

  /// @brief The `background-*` values at one index of an element's background layers.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#layering
  struct BackgroundLayer
  {
  private:
    computed::ImageOrNone _image {InitialImage()};
    computed::PositionX _positionX {InitialPositionX()};
    computed::PositionY _positionY {InitialPositionY()};
    computed::BackgroundSize _size {InitialSize()};
    computed::RepeatStyle _repeat {InitialRepeat()};
    computed::FillAttachment _attachment {InitialAttachment()};
    computed::FillBox _clip {InitialClip()};
    computed::FillBox _origin {InitialOrigin()};
    computed::MixBlendMode _blendMode {InitialBlendMode()};

    KRYS_BACKGROUND_LAYER_PROPERTIES(KRYS_DECLARE_COORDINATED_VALUE_LIST_IS_SET_AND_IS_FILLED_MEMBERS)

  public:
    BackgroundLayer() noexcept = default;

    /// @brief A layer with @p image and the other values initial.
    explicit BackgroundLayer(computed::ImageOrNone image) noexcept;

    /// @brief A layer without an image, as the initial `background-image` is.
    explicit BackgroundLayer(keywords::None) noexcept;

    // MARK: Values

    KRYS_NODISCARD const computed::ImageOrNone &GetImage() const noexcept
    {
      return _image;
    }

    KRYS_NODISCARD const computed::PositionX &GetPositionX() const noexcept
    {
      return _positionX;
    }

    KRYS_NODISCARD const computed::PositionY &GetPositionY() const noexcept
    {
      return _positionY;
    }

    KRYS_NODISCARD const computed::BackgroundSize &GetSize() const noexcept
    {
      return _size;
    }

    KRYS_NODISCARD const computed::RepeatStyle &GetRepeat() const noexcept
    {
      return _repeat;
    }

    KRYS_NODISCARD computed::FillAttachment GetAttachment() const noexcept
    {
      return _attachment;
    }

    KRYS_NODISCARD computed::FillBox GetClip() const noexcept
    {
      return _clip;
    }

    KRYS_NODISCARD computed::FillBox GetOrigin() const noexcept
    {
      return _origin;
    }

    KRYS_NODISCARD computed::MixBlendMode GetBlendMode() const noexcept
    {
      return _blendMode;
    }

    // MARK: Initial values (css-backgrounds-3's and compositing-1's property definitions)

    KRYS_NODISCARD static computed::ImageOrNone InitialImage() noexcept
    {
      return keywords::None {};
    }

    KRYS_NODISCARD static computed::PositionX InitialPositionX() noexcept
    {
      using namespace css::literals;
      return 0_css_percentage;
    }

    KRYS_NODISCARD static computed::PositionY InitialPositionY() noexcept
    {
      using namespace css::literals;
      return 0_css_percentage;
    }

    KRYS_NODISCARD static computed::BackgroundSize InitialSize() noexcept
    {
      return keywords::Auto {};
    }

    KRYS_NODISCARD constexpr static computed::RepeatStyle InitialRepeat() noexcept
    {
      return {.Values {css::computed::FillRepeat::Repeat, css::computed::FillRepeat::Repeat}};
    }

    KRYS_NODISCARD constexpr static computed::FillAttachment InitialAttachment() noexcept
    {
      return computed::FillAttachment::ScrollBackground;
    }

    KRYS_NODISCARD constexpr static computed::FillBox InitialClip() noexcept
    {
      return computed::FillBox::BorderBox;
    }

    KRYS_NODISCARD constexpr static computed::FillBox InitialOrigin() noexcept
    {
      return computed::FillBox::PaddingBox;
    }

    KRYS_NODISCARD constexpr static computed::MixBlendMode InitialBlendMode() noexcept
    {
      return computed::MixBlendMode::Normal;
    }

    // MARK: Queries

    KRYS_NODISCARD bool HasImage() const noexcept
    {
      return _image.IsImage();
    }

    /// @brief Whether the layer's image is known to hide everything under it: it has no transparent pixels,
    /// and it isn't blended with what's under it.
    KRYS_NODISCARD bool HasOpaqueImage(const RenderElement &) const noexcept;

    KRYS_NODISCARD bool HasRepeatXY() const noexcept
    {
      return _repeat == css::computed::FillRepeat::Repeat;
    }

    KRYS_NODISCARD bool operator==(const BackgroundLayer &) const noexcept = default;

    // MARK: Coordinated value list

    KRYS_BACKGROUND_LAYER_REFERENCE_PROPERTIES(
      KRYS_DECLARE_COORDINATED_VALUE_LIST_GETTER_AND_SETTERS_REFERENCE)
    KRYS_BACKGROUND_LAYER_VALUE_PROPERTIES(KRYS_DECLARE_COORDINATED_VALUE_LIST_GETTER_AND_SETTERS_VALUE)

    /// @brief `background-position`, the shorthand for the two position longhands.
    KRYS_NODISCARD static computed::Position InitialPosition() noexcept
    {
      return {InitialPositionX(), InitialPositionY()};
    }

    KRYS_NODISCARD computed::Position GetPosition() const noexcept
    {
      return {_positionX, _positionY};
    }

    void SetPosition(computed::Position position) noexcept
    {
      SetPositionX(krys::move(position.X));
      SetPositionY(krys::move(position.Y));
    }

    void FillPosition(computed::Position &&position) noexcept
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

    constexpr static auto ComputedValueUsesUsedValues = true;

    /// @brief `background-image` decides how many layers there are.
    constexpr static auto BaseProperty = PropertyNameConstant<PropertyId::BackgroundImage> {};

    constexpr static auto Properties =
      Tuple {KRYS_BACKGROUND_LAYER_PROPERTIES(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY)};

    KRYS_NODISCARD static BackgroundLayer Clone(const BackgroundLayer &layer) noexcept
    {
      return layer;
    }

    KRYS_NODISCARD bool IsInitial() const noexcept
    {
      return _image.IsNone();
    }

  private:
    // The coordinated value list macros reach the members through this.
    KRYS_NODISCARD BackgroundLayer &Data() noexcept
    {
      return *this;
    }

    KRYS_NODISCARD const BackgroundLayer &Data() const noexcept
    {
      return *this;
    }
  };
}

namespace krys::web::css
{
  KRYS_BACKGROUND_LAYER_REFERENCE_PROPERTIES(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_REFERENCE)
  KRYS_BACKGROUND_LAYER_VALUE_PROPERTIES(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_VALUE)
  KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_SHORTHAND(css::computed::BackgroundLayer,
                                                                  BackgroundPosition, css::computed::Position,
                                                                  position, Position)
}

#undef KRYS_BACKGROUND_LAYER_REFERENCE_PROPERTIES
#undef KRYS_BACKGROUND_LAYER_VALUE_PROPERTIES
#undef KRYS_BACKGROUND_LAYER_PROPERTIES
