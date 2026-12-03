#include "Krystal.Booey/ImageBufferTextures.hpp"
#include "Krystal.Booey/Compositing/EngineTextureLayer.hpp"
#include "Krystal.Booey/GraphicsContextRender2D.hpp"
#include "Krystal.Booey/ImageBufferRender2DBackend.hpp"
#include "Krystal.Booey/NativeImageTextures.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBufferDisplayListBackend.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"

namespace krys::boo
{
  ImageBufferTextures::ImageBufferTextures(gfx::Device &device, text::FontFaceCache &fonts) noexcept
      : _device(device), _fonts(fonts), _images(NativeImageTextures::ForDevice(device))
  {
  }

  ImageBufferTextures::~ImageBufferTextures() noexcept
  {
    _filters = nullptr;
    _renderers.clear();
    for (const auto &pooled : _pool)
    {
      _device.Destroy(pooled.Texture);
    }
  }

  gfx::TextureHandle ImageBufferTextures::Render(web::ImageBuffer &buffer,
                                                 gfx::CommandBuffer &commands) noexcept
  {
    // Krystal.Booey makes every accelerated buffer. Painting it draws everything drawn so far.
    if (buffer.GetRenderingMode() == web::RenderingMode::Accelerated)
    {
      auto *accelerated = static_cast<ImageBufferRender2DBackend *>(buffer.Backend());
      if (!accelerated)
      {
        return {};
      }
      accelerated->FlushContext();
      return Render(*accelerated, commands);
    }

    const auto identifier = buffer.GetRenderingResourceIdentifier().ToUInt64();
    if (const auto found = _rendered.find(identifier); found != _rendered.end())
    {
      return found->second;
    }

    // Every other image buffer records into a display list.
    auto *backend = static_cast<web::ImageBufferDisplayListBackend *>(buffer.Backend());
    const auto size = buffer.BackendSize();
    if (!backend || size.IsEmpty())
    {
      return {};
    }
    const auto width = static_cast<uint32>(size.Width());
    const auto height = static_cast<uint32>(size.Height());
    const auto texture = Acquire(width, height);
    auto *renderer = RendererForDepth();
    if (!texture.IsValid() || !renderer)
    {
      return {};
    }

    const auto displayList = backend->CopyDisplayList();
    ++_depth;
    renderer->Begin(commands, {.Texture = texture,
                               .Width = width,
                               .Height = height,
                               .Format = gfx::TextureFormat::RGBA8Unorm,
                               .ClearColour = Array<float, 4> {0.f, 0.f, 0.f, 0.f}});
    // A luminance mask's drawing goes through a layer that turns its luminance into alpha.
    if (backend->IsLuminanceMask())
    {
      renderer->BeginLayer(
        1.f, BlendMode::Normal,
        LayerFilter::LuminanceToAlpha(backend->LuminanceMaskColorSpace() == DestinationColourSpace::LinearSRGB
                                        ? FilterColourSpace::LinearSRGB
                                        : FilterColourSpace::SRGB));
    }
    {
      GraphicsContextRender2D context(
        *renderer, _fonts, {0.f, 0.f, static_cast<float>(width), static_cast<float>(height)}, this);
      context.DrawDisplayList(*displayList);
    }
    if (backend->IsLuminanceMask())
    {
      renderer->EndLayer();
    }
    renderer->End();
    --_depth;

    _rendered[identifier] = texture;
    return texture;
  }

  gfx::TextureHandle ImageBufferTextures::Render(ImageBufferRender2DBackend &backend,
                                                 gfx::CommandBuffer &commands) noexcept
  {
    auto *renderer = RendererForDepth();
    if (!renderer)
    {
      return {};
    }
    ++_depth;
    const auto texture = backend.Render(*renderer, _fonts, *this, commands);
    --_depth;
    return texture;
  }

  gfx::TextureHandle ImageBufferTextures::Copy(gfx::TextureHandle texture, const RectF &source, uint32 width,
                                               uint32 height, gfx::CommandBuffer &commands) noexcept
  {
    const auto copy = Acquire(width, height);
    auto *renderer = RendererForDepth();
    if (!copy.IsValid() || !renderer)
    {
      return {};
    }
    renderer->Begin(commands, {.Texture = copy,
                               .Width = width,
                               .Height = height,
                               .Format = gfx::TextureFormat::RGBA8Unorm,
                               .ClearColour = Array<float, 4> {0.f, 0.f, 0.f, 0.f}});
    renderer->DrawImage(texture, source, {0.f, 0.f, static_cast<float>(width), static_cast<float>(height)});
    renderer->End();
    return copy;
  }

  gfx::TextureHandle ImageBufferTextures::Upload(web::NativeImage &image) noexcept
  {
    return _images->Texture(image);
  }

  gfx::FilterRenderer2D *ImageBufferTextures::Filters() noexcept
  {
    if (!_filters)
    {
      auto filters = gfx::FilterRenderer2D::Create(_device);
      if (!filters)
      {
        return nullptr;
      }
      _filters = krys::move(*filters);
    }
    return _filters.get();
  }

  void ImageBufferTextures::Release() noexcept
  {
    for (auto &pooled : _pool)
    {
      pooled.InUse = false;
    }
    _rendered.clear();
    _images->DestroyRetiredTextures();
  }

  gfx::TextureHandle ImageBufferTextures::Acquire(uint32 width, uint32 height) noexcept
  {
    for (auto &pooled : _pool)
    {
      if (!pooled.InUse && pooled.Width == width && pooled.Height == height)
      {
        pooled.InUse = true;
        return pooled.Texture;
      }
    }
    auto texture = _device.CreateTexture(
      {.Format = gfx::TextureFormat::RGBA8Unorm,
       .Width = width,
       .Height = height,
       .Usage = EnumSet<gfx::TextureUsage> {gfx::TextureUsage::RenderTarget, gfx::TextureUsage::Sampled},
       .DebugName = u8"UI.ImageBuffer"});
    if (!texture)
    {
      return {};
    }
    _pool.push_back({.Texture = *texture, .Width = width, .Height = height, .InUse = true});
    return *texture;
  }

  gfx::Renderer2D *ImageBufferTextures::RendererForDepth() noexcept
  {
    while (_renderers.size() <= _depth)
    {
      auto renderer = gfx::Renderer2D::Create(_device);
      if (!renderer)
      {
        return nullptr;
      }
      _renderers.push_back(krys::move(*renderer));
    }
    return _renderers[_depth].get();
  }
}
