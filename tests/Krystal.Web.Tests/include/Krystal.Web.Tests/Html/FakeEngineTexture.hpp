#pragma once

#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerContentsDisplayDelegate.hpp"
#include "Krystal.Web/Html/Canvas/EngineTexture.hpp"

namespace krys::web::tests
{
  /// @brief A delegate that shows nothing: compositing tests check which layer has it.
  class FakeDisplayDelegate final : public GraphicsLayerContentsDisplayDelegate
  {
  };

  /// @brief An engine texture in memory, of one colour, with a delegate of its own.
  class FakeEngineTexture final : public html::EngineTexture
  {
  public:
    SizeI TextureSize;
    Ref<FakeDisplayDelegate> Delegate {AdoptRef(*new FakeDisplayDelegate())};
    RefPtr<NativeImage> Image;

    explicit FakeEngineTexture(SizeI size, uint32 argb = 0xFF'33'66'99u) noexcept : TextureSize(size)
    {
      Image = NativeImage::Create(
        img::Bitmap::Create(size, List<uint32>(static_cast<size_t>(size.UnclampedArea()), argb),
                            AlphaPremultiplication::Premultiplied));
    }

    KRYS_NODISCARD SizeI Size() const noexcept override
    {
      return TextureSize;
    }

    KRYS_NODISCARD RefPtr<GraphicsLayerContentsDisplayDelegate>
      LayerContentsDisplayDelegate() noexcept override
    {
      return Delegate;
    }

    KRYS_NODISCARD RefPtr<NativeImage> GetNativeImage() noexcept override
    {
      return Image;
    }
  };
}
