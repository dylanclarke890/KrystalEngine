#include "Krystal.Web/CSS/Images/StyleGeneratedImage.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Images/GeneratedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedImageClient.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include <algorithm>
#include <chrono>

namespace krys::web
{
  namespace
  {
    // A drawn image is dropped one to two of these after it was last asked for.
    constexpr auto DrawnImageSweepInterval = std::chrono::seconds(3);
  }

  StyleGeneratedImage::StyleGeneratedImage(Kind kind, bool fixedSize) noexcept
      : StyleImage {kind}, _fixedSize {fixedSize}, _sweepTimer {*this, &StyleGeneratedImage::SweepDrawnImages}
  {
  }

  StyleGeneratedImage::~StyleGeneratedImage() noexcept = default;

  void StyleGeneratedImage::AddClient(RenderElement &renderer) noexcept
  {
    _clients[&renderer]++;
  }

  void StyleGeneratedImage::RemoveClient(RenderElement &renderer) noexcept
  {
    auto client = _clients.find(&renderer);
    krys_debug_assert_msg(client != _clients.end(), "Removing a renderer that isn't a client.");
    if (client != _clients.end() && --client->second == 0)
    {
      _clients.erase(client);
    }
  }

  bool StyleGeneratedImage::HasClient(RenderElement &renderer) const noexcept
  {
    return _clients.contains(&renderer);
  }

  void StyleGeneratedImage::AddClient(CachedImageClient &client) noexcept
  {
    _imageClients[&client]++;
  }

  void StyleGeneratedImage::RemoveClient(CachedImageClient &client) noexcept
  {
    auto found = _imageClients.find(&client);
    krys_debug_assert_msg(found != _imageClients.end(), "Removing what isn't a client.");
    if (found != _imageClients.end() && --found->second == 0)
    {
      _imageClients.erase(found);
    }
  }

  void StyleGeneratedImage::NotifyClients() noexcept
  {
    for (const auto &[client, count] : _clients)
    {
      client->ImageChanged(static_cast<WrappedImagePtr>(this));
    }
    for (const auto &[client, count] : _imageClients)
    {
      client->ImageChanged(nullptr);
    }
  }

  SizeF StyleGeneratedImage::ImageSize(const RenderElement *renderer, float multiplier,
                                       img::ImageOrientation orientation) const noexcept
  {
    if (!_fixedSize)
    {
      return _containerSize;
    }

    auto size = FixedSize(renderer, orientation);
    if (multiplier == 1)
    {
      return size;
    }

    // Zooming out doesn't shrink a side that has a size below a device pixel.
    float devicePixel = renderer ? 1 / renderer->GetDocument().DeviceScaleFactor() : 1.f;
    auto zoomed = [&](float side)
    {
      return side > 0 ? std::max(side * multiplier, devicePixel) : side * multiplier;
    };
    return {zoomed(size.Width()), zoomed(size.Height())};
  }

  ImageNaturalDimensions
    StyleGeneratedImage::NaturalDimensions(const RenderElement *renderer,
                                           img::ImageOrientation orientation) const noexcept
  {
    // Unzoomed, the image is a whole number of device pixels.
    float deviceScaleFactor = renderer ? renderer->GetDocument().DeviceScaleFactor() : 1;
    SizeF size = FloorSizeToDevicePixels(LayoutSize(ImageSize(renderer, 1, orientation)), deviceScaleFactor);
    return {.Width = size.Width(), .Height = size.Height(), .Ratio = size};
  }

  GeneratedImage *StyleGeneratedImage::CachedImageForSize(SizeF size) noexcept
  {
    if (size.IsEmpty())
    {
      return nullptr;
    }
    auto drawn = std::ranges::find(_drawnImages, size, &DrawnImage::Size);
    if (drawn == _drawnImages.end())
    {
      return nullptr;
    }
    drawn->Used = true;
    return drawn->Image.get();
  }

  void StyleGeneratedImage::SaveCachedImageForSize(SizeF size, GeneratedImage &image) noexcept
  {
    krys_debug_assert_msg(!std::ranges::contains(_drawnImages, size, &DrawnImage::Size),
                          "An image of this size is already kept.");
    _drawnImages.push_back({.Size = size, .Image = ShareRef(image)});
    if (!_sweepTimer.IsActive())
    {
      _sweepTimer.StartRepeating(DrawnImageSweepInterval);
    }
  }

  void StyleGeneratedImage::SweepDrawnImages() noexcept
  {
    std::erase_if(_drawnImages, [](const DrawnImage &drawn) { return !drawn.Used; });
    for (auto &drawn : _drawnImages)
    {
      drawn.Used = false;
    }
    if (_drawnImages.empty())
    {
      _sweepTimer.Stop();
    }
  }
}
