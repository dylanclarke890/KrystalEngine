#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"
#include "Krystal.Web/CSS/Images/StyleInvalidImage.hpp"

namespace krys::web
{
  class Document;

  /// @brief An image an `image-set()` or `cursor` can choose, at its resolution.
  struct ImageCandidate
  {
    RefPtr<StyleImage> Image {StyleInvalidImage::Create()};
    /// @brief Image pixels per CSS pixel.
    float ScaleFactor {1};
    /// @brief The `type()` it was given, which has to be one the engine decodes.
    Maybe<CSSOMString> MimeType;

    /// @brief The type isn't compared: it only decides whether the candidate can be chosen.
    KRYS_NODISCARD bool operator==(const ImageCandidate &other) const noexcept
    {
      return Image == other.Image && ScaleFactor == other.ScaleFactor;
    }
  };

  /// @brief An image that chooses one image when it loads and is that image from then on: until then, it has
  /// no size and draws nothing.
  class StyleSelectingImage : public StyleImage
  {
  private:
    RefPtr<StyleImage> _chosen;
    bool _loaded {false};

  public:
    ~StyleSelectingImage() noexcept override;

    KRYS_NODISCARD WrappedImagePtr Data() const noexcept final
    {
      return _chosen ? _chosen->Data() : nullptr;
    }

    KRYS_NODISCARD bool IsPending() const noexcept final
    {
      return !_loaded;
    }

    /// @brief Chooses the image and loads it.
    void Load(CachedResourceLoader &, const ResourceLoaderOptions &) noexcept final;

    KRYS_NODISCARD bool IsLoaded(const RenderElement *) const noexcept final;

    KRYS_NODISCARD bool ErrorOccurred() const noexcept final;

    KRYS_NODISCARD CachedImage *GetCachedImage() const noexcept final;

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

    KRYS_NODISCARD float ImageScaleFactor() const noexcept final;

    void SetContainerContextForRenderer(const RenderElement &, const SizeF &, float) noexcept final;

    KRYS_NODISCARD bool CanRender(const RenderElement *, float multiplier) const noexcept final;

    KRYS_NODISCARD RefPtr<Image> ImageForStyle(const css::ComputedStyle &style, const SizeF &size,
                                               const GraphicsContext &destinationContext) const noexcept final
    {
      return _chosen ? _chosen->ImageForStyle(style, size, destinationContext) : nullptr;
    }

    KRYS_NODISCARD RefPtr<Image> GetImage(const RenderElement *, const SizeF &, const GraphicsContext &,
                                          bool isForFirstLine) const noexcept final;

    KRYS_NODISCARD bool KnownToBeOpaque(const RenderElement &) const noexcept final;

    /// @brief The chosen image, or null before the image loads.
    KRYS_NODISCARD StyleImage *SelectedImage() noexcept final
    {
      return _chosen.get();
    }

    KRYS_NODISCARD const StyleImage *SelectedImage() const noexcept final
    {
      return _chosen.get();
    }

  protected:
    explicit StyleSelectingImage(Kind) noexcept;

    /// @brief Whether both have loaded and chosen equal images.
    KRYS_NODISCARD bool ChoseEqualImages(const StyleSelectingImage &) const noexcept;

    /// @brief The image to use in @p document.
    KRYS_NODISCARD virtual ImageCandidate ChooseImage(const Document &document) noexcept = 0;
  };
}
