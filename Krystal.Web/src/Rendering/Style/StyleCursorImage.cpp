#include "Krystal.Web/Rendering/Style/StyleCursorImage.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/UI/Specified/Cursor.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Rendering/Style/StyleImageSet.hpp"

namespace krys::web
{
  Ref<StyleCursorImage> StyleCursorImage::Create(Ref<StyleImage> image, Maybe<PointI> hotSpot,
                                                 css::computed::Url url) noexcept
  {
    return AdoptRef(*new StyleCursorImage(krys::move(image), hotSpot, krys::move(url)));
  }

  StyleCursorImage::StyleCursorImage(Ref<StyleImage> image, Maybe<PointI> hotSpot,
                                     css::computed::Url url) noexcept
      : StyleSelectingImage {Kind::Cursor}, _image {krys::move(image)}, _hotSpot {hotSpot},
        _url {krys::move(url)}
  {
  }

  StyleCursorImage::~StyleCursorImage() noexcept = default;

  bool StyleCursorImage::Equals(const StyleImage &other) const noexcept
  {
    const auto *cursor = DynamicDowncast<StyleCursorImage>(other);
    return cursor && Equals(*cursor);
  }

  bool StyleCursorImage::Equals(const StyleCursorImage &other) const noexcept
  {
    return EqualInputImages(other) && ChoseEqualImages(other);
  }

  bool StyleCursorImage::EqualInputImages(const StyleCursorImage &other) const noexcept
  {
    return ArePointingToEqualData(_image, other._image);
  }

  css::specified::Image StyleCursorImage::ToSpecified(const css::ComputedStyle &style) const noexcept
  {
    return _image->ToSpecified(style);
  }

  css::specified::CursorImage
    StyleCursorImage::ToSpecifiedCursorImage(const css::ComputedStyle &style) const noexcept
  {
    using HotSpotNumbers = css::SpaceSeparated<css::specified::CursorHotSpot>;
    Maybe<HotSpotNumbers> hotSpot;
    if (_hotSpot)
    {
      hotSpot = HotSpotNumbers {css::specified::Number<> {static_cast<double>(_hotSpot->X())},
                                css::specified::Number<> {static_cast<double>(_hotSpot->Y())}};
    }
    return css::specified::CursorImage {_image->ToSpecified(style), krys::move(hotSpot)};
  }

  bool StyleCursorImage::UsesDataProtocol() const noexcept
  {
    return _url.Resolved.ProtocolIsData();
  }

  ImageCandidate StyleCursorImage::ChooseImage(const Document &document) noexcept
  {
    // An image set chooses for the device; a single image is used at its own resolution.
    if (auto *set = DynamicDowncast<StyleImageSet>(_image.get()))
    {
      return set->ChooseImage(document);
    }
    return {.Image = _image};
  }
}
