#include "Krystal.Web/CSS/Images/StyleSelectingImage.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Web/CSS/Images/StyleCachedImage.hpp"
#include "Krystal.Web/CSS/Images/StyleGeneratedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"

namespace krys::web
{
  StyleSelectingImage::StyleSelectingImage(Kind kind) noexcept : StyleImage {kind}
  {
  }

  StyleSelectingImage::~StyleSelectingImage() noexcept = default;

  bool StyleSelectingImage::ChoseEqualImages(const StyleSelectingImage &other) const noexcept
  {
    return _loaded && other._loaded && ArePointingToEqualData(_chosen, other._chosen);
  }

  void StyleSelectingImage::Load(CachedResourceLoader &loader, const ResourceLoaderOptions &options) noexcept
  {
    krys_debug_assert_msg(!_loaded, "The image is already loaded.");
    krys_debug_assert(loader.GetDocument());
    _loaded = true;

    // Candidates are `url()` images or generated ones (including the invalid image when none can be used).
    auto candidate = ChooseImage(*loader.GetDocument());
    if (auto *url = DynamicDowncast<StyleCachedImage>(candidate.Image.get()))
    {
      // The candidate's resolution, rather than the one the image was made with, sizes it.
      _chosen = StyleCachedImage::CopyOverridingScaleFactor(*url, candidate.ScaleFactor);
      // A copy that shares the resource is already requested.
      if (_chosen->IsPending())
      {
        _chosen->Load(loader, options);
      }
      return;
    }
    krys_debug_assert(Is<StyleGeneratedImage>(*candidate.Image));
    _chosen = krys::move(candidate.Image);
    _chosen->Load(loader, options);
  }

  bool StyleSelectingImage::IsLoaded(const RenderElement *renderer) const noexcept
  {
    return _chosen && _chosen->IsLoaded(renderer);
  }

  bool StyleSelectingImage::ErrorOccurred() const noexcept
  {
    return _chosen && _chosen->ErrorOccurred();
  }

  CachedImage *StyleSelectingImage::GetCachedImage() const noexcept
  {
    return _chosen ? _chosen->GetCachedImage() : nullptr;
  }

  void StyleSelectingImage::AddClient(RenderElement &renderer) noexcept
  {
    if (_chosen)
    {
      _chosen->AddClient(renderer);
    }
  }

  void StyleSelectingImage::RemoveClient(RenderElement &renderer) noexcept
  {
    if (_chosen)
    {
      _chosen->RemoveClient(renderer);
    }
  }

  bool StyleSelectingImage::HasClient(RenderElement &renderer) const noexcept
  {
    return _chosen && _chosen->HasClient(renderer);
  }

  void StyleSelectingImage::AddClient(CachedImageClient &client) noexcept
  {
    if (_chosen)
    {
      _chosen->AddClient(client);
    }
  }

  void StyleSelectingImage::RemoveClient(CachedImageClient &client) noexcept
  {
    if (_chosen)
    {
      _chosen->RemoveClient(client);
    }
  }

  bool StyleSelectingImage::UsesImageContainerSize() const noexcept
  {
    return _chosen && _chosen->UsesImageContainerSize();
  }

  bool StyleSelectingImage::ImageHasRelativeWidth() const noexcept
  {
    return _chosen && _chosen->ImageHasRelativeWidth();
  }

  bool StyleSelectingImage::ImageHasRelativeHeight() const noexcept
  {
    return _chosen && _chosen->ImageHasRelativeHeight();
  }

  ImageNaturalDimensions
    StyleSelectingImage::NaturalDimensions(const RenderElement *renderer,
                                           img::ImageOrientation orientation) const noexcept
  {
    return _chosen ? _chosen->NaturalDimensions(renderer, orientation) : ImageNaturalDimensions {};
  }

  SizeF StyleSelectingImage::ImageSize(const RenderElement *renderer, float multiplier,
                                       img::ImageOrientation orientation) const noexcept
  {
    return _chosen ? _chosen->ImageSize(renderer, multiplier, orientation) : SizeF {};
  }

  float StyleSelectingImage::ImageScaleFactor() const noexcept
  {
    return _chosen ? _chosen->ImageScaleFactor() : 1;
  }

  void StyleSelectingImage::SetContainerContextForRenderer(const RenderElement &renderer,
                                                           const SizeF &containerSize,
                                                           float containerZoom) noexcept
  {
    if (_chosen)
    {
      _chosen->SetContainerContextForRenderer(renderer, containerSize, containerZoom);
    }
  }

  bool StyleSelectingImage::CanRender(const RenderElement *renderer, float multiplier) const noexcept
  {
    return _chosen && _chosen->CanRender(renderer, multiplier);
  }

  RefPtr<Image> StyleSelectingImage::GetImage(const RenderElement *renderer, const SizeF &size,
                                              const GraphicsContext &destinationContext,
                                              bool isForFirstLine) const noexcept
  {
    return _chosen ? _chosen->GetImage(renderer, size, destinationContext, isForFirstLine) : nullptr;
  }

  bool StyleSelectingImage::KnownToBeOpaque(const RenderElement &renderer) const noexcept
  {
    return _chosen && _chosen->KnownToBeOpaque(renderer);
  }
}
