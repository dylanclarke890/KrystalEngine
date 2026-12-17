#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundLayer.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"

namespace krys::web::css::computed
{
  BackgroundLayer::BackgroundLayer(computed::ImageOrNone image) noexcept
  {
    // Set, as a layer's image decides whether the layer is one of the list's.
    SetImage(krys::move(image));
  }

  BackgroundLayer::BackgroundLayer(keywords::None none) noexcept
      : BackgroundLayer {computed::ImageOrNone {none}}
  {
  }

  bool BackgroundLayer::HasOpaqueImage(const RenderElement &renderer) const noexcept
  {
    // A blended image mixes with what's under it however opaque it is.
    if (_blendMode != computed::MixBlendMode::Normal)
    {
      return false;
    }
    auto image = _image.TryStyleImage();
    return image && image->KnownToBeOpaque(renderer);
  }
}
