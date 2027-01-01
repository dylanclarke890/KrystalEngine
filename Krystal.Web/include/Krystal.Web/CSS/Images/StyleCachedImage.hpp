#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceHandle.hpp"

namespace krys::web
{
  class LegacyRenderSVGResourceContainer;

  /// @brief A `url()` image: loaded through the resource loader, or, when the URL's fragment names an SVG
  /// paint server or mask in the document (or in the SVG image it loads), drawn from that resource.
  // https://drafts.csswg.org/css-images-3/#url-notation
  class StyleCachedImage final : public StyleImage
  {
  private:
    css::computed::Url _url;
    /// @brief As `css::specified::ImageUrl::InitiatorType`; empty for CSS.
    CSSOMStringAtom _initiatorType;
    /// @brief The resolution it was chosen at in an `image-set()`, as image pixels per CSS pixel.
    float _scaleFactor;
    CachedResourceHandle<CachedImage> _resource;
    bool _requested;
    /// @brief The size of the area it's drawn into, which an SVG resource takes.
    SizeF _containerSize;
    /// @brief Whether the URL was found to name an SVG resource, once that's been looked for.
    mutable Maybe<bool> _namesSVGResource;

  public:
    /// @param initiatorType As `css::specified::ImageUrl::InitiatorType`.
    /// @param resource The image, if the document has already requested it; the style image then doesn't
    /// request it again.
    KRYS_NODISCARD static Ref<StyleCachedImage> Create(css::computed::Url url, CSSOMStringAtom initiatorType,
                                                       CachedResourceHandle<CachedImage> resource = {},
                                                       float scaleFactor = 1) noexcept;

    /// @brief @p image at another resolution: itself if it's already at @p scaleFactor, otherwise a copy that
    /// shares its resource.
    KRYS_NODISCARD static Ref<StyleCachedImage> CopyOverridingScaleFactor(StyleCachedImage &image,
                                                                          float scaleFactor) noexcept;

    ~StyleCachedImage() noexcept override;

    KRYS_NODISCARD bool Equals(const StyleImage &) const noexcept final;

    /// @brief Whether the two load the same image at the same resolution.
    KRYS_NODISCARD bool Equals(const StyleCachedImage &) const noexcept;

    KRYS_NODISCARD css::specified::Image ToSpecified(const css::ComputedStyle &) const noexcept final;

    KRYS_NODISCARD WrappedImagePtr Data() const noexcept final
    {
      return _resource.get();
    }

    KRYS_NODISCARD bool IsPending() const noexcept final
    {
      return !_requested;
    }

    void Load(CachedResourceLoader &, const ResourceLoaderOptions &) noexcept final;

    KRYS_NODISCARD bool IsLoaded(const RenderElement *) const noexcept final;

    KRYS_NODISCARD bool ErrorOccurred() const noexcept final;

    KRYS_NODISCARD bool HasImage() const noexcept final;

    KRYS_NODISCARD CachedImage *GetCachedImage() const noexcept final
    {
      return _resource.get();
    }

    KRYS_NODISCARD css::computed::Url Url() const noexcept final
    {
      return _url;
    }

    KRYS_NODISCARD bool UsesDataProtocol() const noexcept final;

    void AddClient(RenderElement &) noexcept final;

    void RemoveClient(RenderElement &) noexcept final;

    KRYS_NODISCARD bool HasClient(RenderElement &) const noexcept final;

    void AddClient(CachedImageClient &) noexcept final;

    void RemoveClient(CachedImageClient &) noexcept final;

    KRYS_NODISCARD bool UsesImageContainerSize() const noexcept final;

    KRYS_NODISCARD bool ImageHasRelativeWidth() const noexcept final;

    KRYS_NODISCARD bool ImageHasRelativeHeight() const noexcept final;

    KRYS_NODISCARD ImageNaturalDimensions NaturalDimensions(const RenderElement *,
                                                            img::ImageOrientation) const noexcept final;

    KRYS_NODISCARD SizeF ImageSize(const RenderElement *, float multiplier,
                                   img::ImageOrientation) const noexcept final;

    KRYS_NODISCARD float ImageScaleFactor() const noexcept final
    {
      return _scaleFactor;
    }

    void SetContainerContextForRenderer(const RenderElement &, const SizeF &containerSize,
                                        float containerZoom) noexcept final;

    KRYS_NODISCARD bool CanRender(const RenderElement *, float multiplier) const noexcept final;

    KRYS_NODISCARD RefPtr<Image> GetImage(const RenderElement *, const SizeF &, const GraphicsContext &,
                                          bool isForFirstLine) const noexcept final;

    KRYS_NODISCARD RefPtr<Image>
      ImageForStyle(const css::ComputedStyle &style, const SizeF &size,
                    const GraphicsContext &destinationContext) const noexcept final;

    KRYS_NODISCARD bool KnownToBeOpaque(const RenderElement &) const noexcept final;

  private:
    StyleCachedImage(css::computed::Url, CSSOMStringAtom, CachedResourceHandle<CachedImage>, float) noexcept;

    /// @brief Whether in @p orientation, its width and height are the other way round than as its metadata
    /// turns it.
    KRYS_NODISCARD bool IsTurnedAside(img::ImageOrientation orientation) const noexcept;

    /// @brief The SVG resource the URL's fragment names for @p renderer, if any.
    KRYS_NODISCARD LegacyRenderSVGResourceContainer *
      SVGResource(const RenderElement *renderer) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_STYLE_IMAGE(StyleCachedImage, IsCachedImage)
