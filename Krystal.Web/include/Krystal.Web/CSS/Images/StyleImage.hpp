#pragma once

#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::specified
{
  struct Image;
}

namespace krys::web
{
  class CachedImage;
  class CachedImageClient;
  class CachedResourceLoader;
  class GraphicsContext;
  class RenderElement;
  struct ResourceLoaderOptions;

  /// @brief Identifies the image data behind a style image, as image clients are told it changed.
  using WrappedImagePtr = const void *;

  /// @brief The computed value of an `<image>`: something loaded, generated or chosen from candidates, which
  /// renderers size and draw.
  /// @note The defaults describe an image of no size that's always ready and draws nothing.
  // https://drafts.csswg.org/css-images-3/#image-values
  class StyleImage : public RefCounted<StyleImage>, public CanMakeWeakPtr<StyleImage>
  {
  protected:
    /// @brief The concrete class, for the `Is*` checks.
    enum class Kind : uint8
    {
      Url,
      Cursor,
      ImageSet,
      Filter,
      Crossfade,
      Gradient,
      Invalid,
    };

  private:
    Kind _kind;

  protected:
    explicit StyleImage(Kind kind) noexcept : _kind {kind}
    {
    }

  public:
    virtual ~StyleImage() noexcept = default;

    KRYS_NODISCARD bool operator==(const StyleImage &other) const noexcept
    {
      return Equals(other);
    }

    KRYS_NODISCARD virtual bool Equals(const StyleImage &) const noexcept = 0;

    /// @brief The value the image was computed from, for serialising it.
    KRYS_NODISCARD virtual css::specified::Image ToSpecified(const css::ComputedStyle &) const noexcept = 0;

    /// @brief What image clients are told changed when the image does.
    KRYS_NODISCARD virtual WrappedImagePtr Data() const noexcept = 0;

#pragma region Loading

    /// @brief Whether `Load` still has to be called before the image is used.
    KRYS_NODISCARD virtual bool IsPending() const noexcept = 0;

    /// @brief Requests the image's resources.
    virtual void Load(CachedResourceLoader &, const ResourceLoaderOptions &) noexcept = 0;

    KRYS_NODISCARD virtual bool IsLoaded(const RenderElement *) const noexcept
    {
      return true;
    }

    KRYS_NODISCARD virtual bool ErrorOccurred() const noexcept
    {
      return false;
    }

    /// @brief Whether there's image data, loaded or not.
    KRYS_NODISCARD virtual bool HasImage() const noexcept
    {
      return false;
    }

    /// @brief The loaded image, if this is or has selected one.
    KRYS_NODISCARD virtual CachedImage *GetCachedImage() const noexcept
    {
      return nullptr;
    }

    /// @brief Whether the image draws a loaded one: it is one, or it has selected one.
    KRYS_NODISCARD bool HasCachedImage() const noexcept
    {
      return _kind == Kind::Url || SelectedImage()->IsCachedImage();
    }

    /// @brief The URL the image loads from, or an empty one.
    KRYS_NODISCARD virtual css::computed::Url Url() const noexcept
    {
      return {};
    }

    KRYS_NODISCARD virtual bool UsesDataProtocol() const noexcept
    {
      return false;
    }

#pragma endregion

#pragma region Clients

    /// @brief Starts telling @p renderer when the image changes.
    virtual void AddClient(RenderElement &renderer) noexcept = 0;

    virtual void RemoveClient(RenderElement &renderer) noexcept = 0;

    KRYS_NODISCARD virtual bool HasClient(RenderElement &renderer) const noexcept = 0;

    /// @brief Starts telling @p client when the image changes. A generated one doesn't say which cached image
    /// it was.
    virtual void AddClient(CachedImageClient &client) noexcept = 0;

    virtual void RemoveClient(CachedImageClient &client) noexcept = 0;

#pragma endregion

#pragma region Sizing

    /// @brief Whether the image takes the size of the area it's drawn into.
    KRYS_NODISCARD virtual bool UsesImageContainerSize() const noexcept = 0;

    KRYS_NODISCARD virtual bool ImageHasRelativeWidth() const noexcept = 0;

    KRYS_NODISCARD virtual bool ImageHasRelativeHeight() const noexcept = 0;

    KRYS_NODISCARD virtual bool ImageHasNaturalDimensions() const noexcept
    {
      return true;
    }

    /// @brief Its natural dimensions for a renderer, or if that's null, in the given orientation.
    KRYS_NODISCARD virtual ImageNaturalDimensions
      NaturalDimensions(const RenderElement *,
                        img::ImageOrientation = img::ImageOrientation::Orientation::FromImage) const noexcept
    {
      return {};
    }

    /// @brief The image's size for a renderer, or if that's null, in the given orientation, zoomed by
    /// @p multiplier.
    KRYS_NODISCARD virtual SizeF
      ImageSize(const RenderElement *, float /* multiplier */,
                img::ImageOrientation = img::ImageOrientation::Orientation::FromImage) const noexcept
    {
      return {};
    }

    /// @brief How many image pixels there are to a CSS pixel, as an `image-set()` candidate's resolution.
    KRYS_NODISCARD virtual float ImageScaleFactor() const noexcept
    {
      return 1;
    }

    /// @brief Tells the image the size it's drawn into for @p renderer, for images that take that size.
    virtual void SetContainerContextForRenderer(const RenderElement &, const SizeF & /* containerSize */,
                                                float /* containerZoom */) noexcept
    {
    }

#pragma endregion

#pragma region Drawing

    KRYS_NODISCARD virtual bool CanRender(const RenderElement *, float /* multiplier */) const noexcept
    {
      return true;
    }

    /// @brief The image to draw for a renderer, at @p size, into @p destinationContext.
    KRYS_NODISCARD virtual RefPtr<Image> GetImage(const RenderElement *, const SizeF & /* size */,
                                                  const GraphicsContext & /* destinationContext */,
                                                  bool /* isForFirstLine */ = false) const noexcept
    {
      return nullptr;
    }

    /// @brief The image to draw for a box without a renderer, with @p style, at @p size, into
    /// @p destinationContext.
    KRYS_NODISCARD virtual RefPtr<Image>
      ImageForStyle(const css::ComputedStyle &, const SizeF &size,
                    const GraphicsContext &destinationContext) const noexcept
    {
      return GetImage(nullptr, size, destinationContext);
    }

    KRYS_NODISCARD virtual bool KnownToBeOpaque(const RenderElement &) const noexcept
    {
      return false;
    }

    /// @brief The image drawn in this one's place: the candidate an image set chose, or this one.
    KRYS_NODISCARD virtual StyleImage *SelectedImage() noexcept
    {
      return this;
    }

    KRYS_NODISCARD virtual const StyleImage *SelectedImage() const noexcept
    {
      return this;
    }

#pragma endregion

#pragma region Kinds

    /// @brief Whether this is a `url()` image (`StyleCachedImage`).
    KRYS_NODISCARD bool IsCachedImage() const noexcept
    {
      return _kind == Kind::Url;
    }

    KRYS_NODISCARD bool IsCursorImage() const noexcept
    {
      return _kind == Kind::Cursor;
    }

    KRYS_NODISCARD bool IsImageSet() const noexcept
    {
      return _kind == Kind::ImageSet;
    }

    KRYS_NODISCARD bool IsFilterImage() const noexcept
    {
      return _kind == Kind::Filter;
    }

    KRYS_NODISCARD bool IsCrossfadeImage() const noexcept
    {
      return _kind == Kind::Crossfade;
    }

    KRYS_NODISCARD bool IsGradientImage() const noexcept
    {
      return _kind == Kind::Gradient;
    }

    KRYS_NODISCARD bool IsInvalidImage() const noexcept
    {
      return _kind == Kind::Invalid;
    }

    /// @brief Whether this is drawn from its description (`StyleGeneratedImage`) rather than loaded.
    KRYS_NODISCARD bool IsGeneratedImage() const noexcept
    {
      return _kind >= Kind::Filter;
    }

#pragma endregion
  };
}

/// @brief Lets `Is`, `Downcast` and `DynamicDowncast` check a `StyleImage` with @p predicate.
#define KRYS_SPECIALIZE_TYPE_TRAITS_STYLE_IMAGE(ToClassName, predicate)                                      \
  KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::ToClassName)                                             \
    KRYS_NODISCARD static bool IsType(const krys::web::StyleImage &image) noexcept                           \
    {                                                                                                        \
      return image.predicate();                                                                              \
    }                                                                                                        \
  KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
