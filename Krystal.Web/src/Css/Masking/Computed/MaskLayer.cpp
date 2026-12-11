#include "Krystal.Web/Css/Masking/Computed/MaskLayer.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"

namespace krys::web::css::computed
{
  MaskLayer::MaskLayer(computed::ImageOrNone image) noexcept
  {
    // Set, as a layer's image decides whether the layer is one of the list's.
    SetImage(krys::move(image));
  }

  MaskLayer::MaskLayer(keywords::None none) noexcept : MaskLayer {computed::ImageOrNone {none}}
  {
  }

  bool MaskLayer::HasOpaqueImage(const RenderElement &renderer) const noexcept
  {
    // In luminance mode an opaque image can still be a transparent mask (where it's black).
    if (_maskMode == computed::MaskMode::Luminance)
    {
      return false;
    }
    auto image = _image.TryStyleImage();
    return image && image->KnownToBeOpaque(renderer);
  }
}
