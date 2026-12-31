#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"

namespace krys::web
{
  class GeneratedImage;

  /// @brief An image drawn from its description (a gradient, a filter or a crossfade) rather than loaded.
  /// @note It either has a fixed size, which the subclass gives, or takes the size of the area it's drawn
  /// into.
  class StyleGeneratedImage : public StyleImage
  {
  private:
    /// @brief An image drawn at one size, kept for reuse.
    struct DrawnImage
    {
      SizeF Size;
      Ref<GeneratedImage> Image;
      /// @brief Whether it was asked for since the last sweep.
      bool Used {true};
    };

    bool _fixedSize;
    SizeF _containerSize;
    /// @brief How many times each renderer uses the image.
    HashMap<RenderElement *, uint32> _clients;
    HashMap<CachedImageClient *, uint32> _imageClients;
    /// @brief Few sizes are drawn at once, so a list is enough.
    List<DrawnImage> _drawnImages;
    /// @brief Drops the drawn images that weren't asked for between two sweeps.
    Timer _sweepTimer;

  public:
    ~StyleGeneratedImage() noexcept override;

    KRYS_NODISCARD WrappedImagePtr Data() const noexcept final
    {
      return this;
    }

    void AddClient(RenderElement &) noexcept final;

    void RemoveClient(RenderElement &) noexcept final;

    KRYS_NODISCARD bool HasClient(RenderElement &) const noexcept final;

    void AddClient(CachedImageClient &) noexcept final;

    void RemoveClient(CachedImageClient &) noexcept final;

    KRYS_NODISCARD bool UsesImageContainerSize() const noexcept final
    {
      return !_fixedSize;
    }

    KRYS_NODISCARD bool ImageHasRelativeWidth() const noexcept final
    {
      return !_fixedSize;
    }

    KRYS_NODISCARD bool ImageHasRelativeHeight() const noexcept final
    {
      return !_fixedSize;
    }

    KRYS_NODISCARD bool ImageHasNaturalDimensions() const noexcept override
    {
      return _fixedSize;
    }

    KRYS_NODISCARD ImageNaturalDimensions NaturalDimensions(const RenderElement *,
                                                            img::ImageOrientation) const noexcept final;

    KRYS_NODISCARD SizeF ImageSize(const RenderElement *, float multiplier,
                                   img::ImageOrientation) const noexcept final;

    void SetContainerContextForRenderer(const RenderElement &, const SizeF &containerSize,
                                        float) noexcept final
    {
      _containerSize = containerSize;
    }

  protected:
    StyleGeneratedImage(Kind, bool fixedSize) noexcept;

    /// @brief The renderers using the image, with how many times each does.
    KRYS_NODISCARD const HashMap<RenderElement *, uint32> &Clients() const noexcept
    {
      return _clients;
    }

    /// @brief Tells what uses the image that it's changed.
    void NotifyClients() noexcept;

    /// @brief The image drawn at @p size, if it's still kept.
    KRYS_NODISCARD GeneratedImage *CachedImageForSize(SizeF size) noexcept;

    /// @brief Keeps @p image, drawn at @p size, for as long as it keeps being asked for.
    void SaveCachedImageForSize(SizeF size, GeneratedImage &image) noexcept;

    /// @brief The size of a fixed-size image, for @p renderer if there's one or else in @p orientation, at a
    /// zoom of 1.
    KRYS_NODISCARD virtual SizeF FixedSize(const RenderElement *renderer,
                                           img::ImageOrientation orientation) const noexcept = 0;

  private:
    void SweepDrawnImages() noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_STYLE_IMAGE(StyleGeneratedImage, IsGeneratedImage)
