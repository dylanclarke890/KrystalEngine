#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedImageClient.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceHandle.hpp"

namespace krys::web
{
  class Element;

  /// @brief Has @p element's box painted again if it shows, as @p image, which is in it, has another frame.
  /// An animation that doesn't show is resumed once it does.
  /// @return Whether it shows, which only the box layout says.
  VisibleInViewportState ShowImageFrame(Element &element, CachedImage &image,
                                        ImageAnimatingState animatingState) noexcept;

  /// @brief Whether images in @p element may animate.
  KRYS_NODISCARD bool AllowsImageAnimation(const Element &element) noexcept;

  /// @brief The images that the style of an element's box, and those of its marker, first line and first
  /// letter, have. As one loads, changes or has another frame, the box is laid out or painted again.
  class ElementImages final : public CachedImageClient
  {
    KRYS_NON_COPY_MOVABLE(ElementImages);

  private:
    struct UsedImage
    {
      RefPtr<StyleImage> Image;

      /// @brief Whether what's laid out depends on it, rather than only what's painted.
      bool IsLaidOut {false};

      /// @brief How large it was once it had loaded: from then on, only what's painted changes.
      Maybe<SizeF> LoadedSize {};

      KRYS_NODISCARD bool IsSameUse(const UsedImage &other) const noexcept
      {
        return Image == other.Image && IsLaidOut == other.IsLaidOut;
      }
    };

    Element &_element;
    List<UsedImage> _images;
    /// @brief Whether they're being changed, for a style that's applied as it is.
    bool _isUpdating {false};

  public:
    explicit ElementImages(Element &element) noexcept;

    ~ElementImages() noexcept override;

    /// @brief Listens to the images in @p style, rather than those before, for @p element: @p images is what
    /// does, if there are any.
    static void Update(UniquePtr<ElementImages> &images, Element &element,
                       css::ComputedStyle &style) noexcept;

    void ImageChanged(CachedImage *, const RectI * = nullptr) noexcept override;

    VisibleInViewportState ImageFrameAvailable(CachedImage &, ImageAnimatingState,
                                               const RectI *) noexcept override;

    void DidRemoveCachedImageClient(CachedImage &) noexcept override;

    void ScheduleRenderingUpdateForImage(CachedImage &) noexcept override;

    KRYS_NODISCARD bool AllowsAnimation() const noexcept override;

    KRYS_NODISCARD bool UseSystemDarkAppearance() const noexcept override;

  private:
    void Use(List<UsedImage> images) noexcept;

    KRYS_NODISCARD static List<UsedImage> ImagesIn(css::ComputedStyle &style) noexcept;
  };

  /// @brief The animated images that stopped as they were out of view, and the elements they're in.
  class PausedImages
  {
  private:
    struct PausedImage
    {
      WeakPtr<Element> In;
      CachedResourceHandle<CachedImage> Image;
    };

    List<PausedImage> _images;

  public:
    void Add(Element &element, CachedImage &image) noexcept;

    void Remove(const Element &element, const CachedImage &image) noexcept;

    KRYS_NODISCARD bool Contains(const Element &element) const noexcept;

    /// @brief Starts those that show again.
    void ResumeVisible() noexcept;
  };
}
