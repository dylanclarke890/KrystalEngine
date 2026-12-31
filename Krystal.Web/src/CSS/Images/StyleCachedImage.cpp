#include "Krystal.Web/CSS/Images/StyleCachedImage.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceRequest.hpp"
#include "Krystal.Web/Rendering/ReferencedSVGResources.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"
#include "Krystal.Web/SVG/Graphics/SVGResourceImage.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"

namespace krys::web
{
  Ref<StyleCachedImage> StyleCachedImage::Create(css::computed::Url url, CSSOMStringAtom initiatorType,
                                                 CachedResourceHandle<CachedImage> resource,
                                                 float scaleFactor) noexcept
  {
    return AdoptRef(
      *new StyleCachedImage(krys::move(url), krys::move(initiatorType), krys::move(resource), scaleFactor));
  }

  Ref<StyleCachedImage> StyleCachedImage::CopyOverridingScaleFactor(StyleCachedImage &image,
                                                                    float scaleFactor) noexcept
  {
    if (image._scaleFactor == scaleFactor)
    {
      return ShareRef(image);
    }
    return Create(image._url, image._initiatorType, image._resource, scaleFactor);
  }

  StyleCachedImage::StyleCachedImage(css::computed::Url url, CSSOMStringAtom initiatorType,
                                     CachedResourceHandle<CachedImage> resource, float scaleFactor) noexcept
      : StyleImage {Kind::Url}, _url {krys::move(url)}, _initiatorType {krys::move(initiatorType)},
        _scaleFactor {scaleFactor}, _resource {krys::move(resource)},
        _requested {static_cast<bool>(_resource)}
  {
  }

  StyleCachedImage::~StyleCachedImage() noexcept = default;

  bool StyleCachedImage::Equals(const StyleImage &other) const noexcept
  {
    const auto *image = DynamicDowncast<StyleCachedImage>(other);
    return image && Equals(*image);
  }

  bool StyleCachedImage::Equals(const StyleCachedImage &other) const noexcept
  {
    if (this == &other)
    {
      return true;
    }
    // The same URL, or two URLs that the loader gave the same resource.
    bool sameImage = _url == other._url || (_resource && _resource == other._resource);
    return sameImage && _scaleFactor == other._scaleFactor;
  }

  css::specified::Image StyleCachedImage::ToSpecified(const css::ComputedStyle &style) const noexcept
  {
    return css::specified::Image {css::specified::ImageUrl {
      .Location = css::ToSpecified<css::specified::Url>(_url, style),
      .InitiatorType = _initiatorType,
    }};
  }

#pragma region Loading

  void StyleCachedImage::Load(CachedResourceLoader &loader, const ResourceLoaderOptions &options) noexcept
  {
    krys_debug_assert_msg(!_requested, "The image is already requested.");
    krys_debug_assert(loader.GetDocument());
    _requested = true;

    auto requestOptions = options;
    if (_url.Modifiers)
    {
      css::specified::ApplyModifiersToLoaderOptions(*_url.Modifiers, requestOptions);
    }
    CachedResourceRequest request {net::ResourceRequest {_url.Resolved}, requestOptions};
    request.SetInitiatorType(_initiatorType.View().empty() ? CachedResourceRequestInitiatorTypes::CSS
                                                           : _initiatorType.View());
    if (auto resource = loader.RequestImage(krys::move(request)))
    {
      _resource = *resource;
    }
  }

  bool StyleCachedImage::IsLoaded(const RenderElement *renderer) const noexcept
  {
    if (SVGResource(renderer))
    {
      return true;
    }
    return _resource && !_resource->IsLoading();
  }

  bool StyleCachedImage::ErrorOccurred() const noexcept
  {
    // One that couldn't be requested failed too.
    return _resource ? _resource->ErrorOccurred() : _requested;
  }

  bool StyleCachedImage::HasImage() const noexcept
  {
    return _resource && _resource->HasImage();
  }

  bool StyleCachedImage::UsesDataProtocol() const noexcept
  {
    return _url.Resolved.ProtocolIsData();
  }

#pragma endregion

#pragma region Clients

  // The resource tells its clients when it changes; a renderer is one through its image client.

  void StyleCachedImage::AddClient(RenderElement &renderer) noexcept
  {
    krys_debug_assert_msg(_requested, "Clients are added once the image is requested.");
    if (_resource)
    {
      _resource->AddClient(renderer.GetCachedImageClient());
    }
  }

  void StyleCachedImage::RemoveClient(RenderElement &renderer) noexcept
  {
    krys_debug_assert_msg(_requested, "Clients are removed once the image is requested.");
    if (_resource)
    {
      _resource->RemoveClient(renderer.GetCachedImageClient());
    }
  }

  bool StyleCachedImage::HasClient(RenderElement &renderer) const noexcept
  {
    krys_debug_assert_msg(_requested, "Clients are looked up once the image is requested.");
    return _resource && _resource->HasClient(renderer.GetCachedImageClient());
  }

  void StyleCachedImage::AddClient(CachedImageClient &client) noexcept
  {
    if (_resource)
    {
      _resource->AddClient(client);
    }
  }

  void StyleCachedImage::RemoveClient(CachedImageClient &client) noexcept
  {
    if (_resource)
    {
      _resource->RemoveClient(client);
    }
  }

#pragma endregion

#pragma region Sizing

  bool StyleCachedImage::IsTurnedAside(img::ImageOrientation orientation) const noexcept
  {
    const auto *image = _resource ? _resource->GetImage() : nullptr;
    return image && image->Size(orientation) != image->Size();
  }

  bool StyleCachedImage::UsesImageContainerSize() const noexcept
  {
    return _resource && _resource->UsesImageContainerSize();
  }

  bool StyleCachedImage::ImageHasRelativeWidth() const noexcept
  {
    return _resource && _resource->ImageHasRelativeWidth();
  }

  bool StyleCachedImage::ImageHasRelativeHeight() const noexcept
  {
    return _resource && _resource->ImageHasRelativeHeight();
  }

  ImageNaturalDimensions StyleCachedImage::NaturalDimensions(const RenderElement *renderer,
                                                             img::ImageOrientation orientation) const noexcept
  {
    ImageNaturalDimensions dimensions;
    if (SVGResource(renderer))
    {
      // An SVG resource takes the size of the area it's drawn into, in whole device pixels.
      auto size = FloorSizeToDevicePixels(LayoutSize(_containerSize),
                                          renderer ? renderer->GetDocument().DeviceScaleFactor() : 1);
      dimensions = {.Width = size.Width(), .Height = size.Height(), .Ratio = size};
    }
    else if (_resource)
    {
      dimensions = _resource->NaturalDimensions();
      if (IsTurnedAside(renderer ? renderer->GetImageOrientation() : orientation))
      {
        std::swap(dimensions.Width, dimensions.Height);
        dimensions.Ratio = dimensions.Ratio.TransposedSize();
      }
    }
    return dimensions;
  }

  SizeF StyleCachedImage::ImageSize(const RenderElement *renderer, float multiplier,
                                    img::ImageOrientation orientation) const noexcept
  {
    if (SVGResource(renderer))
    {
      return _containerSize;
    }
    if (!_resource)
    {
      return {};
    }
    // A higher resolution image covers fewer CSS pixels.
    auto size = SizeF(_resource->ImageSizeForRenderer(renderer, multiplier)) / _scaleFactor;
    return !renderer && IsTurnedAside(orientation) ? size.TransposedSize() : size;
  }

  void StyleCachedImage::SetContainerContextForRenderer(const RenderElement &renderer,
                                                        const SizeF &containerSize,
                                                        float containerZoom) noexcept
  {
    _containerSize = containerSize;
    if (_resource)
    {
      _resource->SetContainerContextForClient(renderer.GetCachedImageClient(), LayoutSize(containerSize),
                                              containerZoom, _url.Resolved);
    }
  }

#pragma endregion

#pragma region Drawing

  bool StyleCachedImage::CanRender(const RenderElement *renderer, float multiplier) const noexcept
  {
    if (SVGResource(renderer))
    {
      return true;
    }
    return _resource && _resource->CanRender(renderer, multiplier);
  }

  RefPtr<Image> StyleCachedImage::GetImage(const RenderElement *renderer, const SizeF &,
                                           const GraphicsContext &, bool) const noexcept
  {
    krys_debug_assert_msg(_requested, "The image is drawn once it's requested.");
    if (auto *resource = SVGResource(renderer))
    {
      return SVGResourceImage::Create(*resource, _url);
    }
    return _resource ? ShareRefPtr(_resource->ImageForRenderer(renderer)) : nullptr;
  }

  RefPtr<Image> StyleCachedImage::ImageForStyle(const css::ComputedStyle &style, const SizeF &size,
                                                const GraphicsContext &destinationContext) const noexcept
  {
    auto image = GetImage(nullptr, size, destinationContext, false);
    auto *svgImage = image ? DynamicDowncast<SVGImage>(*image) : nullptr;
    if (!svgImage)
    {
      return image;
    }
    if (FlooredSizeI(LayoutSize(size)).IsEmpty())
    {
      return nullptr;
    }
    // An SVG image is laid out at the size it's drawn at.
    auto zoom = style.UsedZoom();
    return SVGImageForContainer::Create(svgImage, size.Scaled(1.f / zoom), zoom, _url.Resolved);
  }

  bool StyleCachedImage::KnownToBeOpaque(const RenderElement &renderer) const noexcept
  {
    return _resource && _resource->CurrentFrameKnownToBeOpaque(&renderer);
  }

#pragma endregion

  LegacyRenderSVGResourceContainer *
    StyleCachedImage::SVGResource(const RenderElement *renderer) const noexcept
  {
    if (!renderer || _namesSVGResource == false)
    {
      return nullptr;
    }

    // Only a URL with a fragment can name a resource.
    if (!_url.Resolved.String().contains(u8'#'))
    {
      _namesSVGResource = false;
      return nullptr;
    }

    // Before the image loads (or without one), the fragment names a resource in the renderer's own document;
    // after, one in the SVG image's.
    LegacyRenderSVGResourceContainer *resource = nullptr;
    if (!_resource)
    {
      auto fragment = svg::FragmentIdentifier(_url, renderer->GetDocument());
      resource =
        ReferencedSVGResources::ReferencedRenderResource(renderer->TreeScopeForSVGReferences(), fragment);
    }
    else
    {
      auto *svgImage = DynamicDowncast<SVGImage>(_resource->GetImage());
      auto root = svgImage ? svgImage->RootElement() : nullptr;
      if (!root)
      {
        return nullptr;
      }
      resource = ReferencedSVGResources::ReferencedRenderResource(
        root->TreeScopeForSVGReferences(), DOMStringAtom {_url.Resolved.FragmentIdentifier()});
    }
    _namesSVGResource = resource != nullptr;
    return resource;
  }
}
