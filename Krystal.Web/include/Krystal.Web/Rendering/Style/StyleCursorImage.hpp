#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Rendering/Style/StyleSelectingImage.hpp"

namespace krys::web::css::specified
{
  struct CursorImage;
}

namespace krys::web
{
  /// @brief An image in a `cursor` value: a `url()` or an `image-set()`, with the point that clicks happen
  /// at.
  // https://drafts.csswg.org/css-ui-4/#cursor
  class StyleCursorImage final : public StyleSelectingImage
  {
  private:
    Ref<StyleImage> _image;
    Maybe<PointI> _hotSpot;
    /// @brief The URL the image was written with; empty for an image set.
    css::computed::Url _url;

  public:
    /// @param url The URL @p image was written with, if it's a `url()`.
    KRYS_NODISCARD static Ref<StyleCursorImage> Create(Ref<StyleImage> image, Maybe<PointI> hotSpot,
                                                       css::computed::Url url) noexcept;

    ~StyleCursorImage() noexcept override;

    KRYS_NODISCARD bool Equals(const StyleImage &) const noexcept final;

    KRYS_NODISCARD bool Equals(const StyleCursorImage &) const noexcept;

    /// @brief Whether the two were written with equal images, whatever they chose.
    KRYS_NODISCARD bool EqualInputImages(const StyleCursorImage &) const noexcept;

    KRYS_NODISCARD css::specified::Image ToSpecified(const css::ComputedStyle &) const noexcept final;

    /// @brief The image with its hot spot, as written.
    KRYS_NODISCARD css::specified::CursorImage
      ToSpecifiedCursorImage(const css::ComputedStyle &) const noexcept;

    KRYS_NODISCARD bool UsesDataProtocol() const noexcept final;

    /// @brief The hot spot it was written with; without one, the image's own (or its top left) is used.
    KRYS_NODISCARD Maybe<PointI> HotSpot() const noexcept
    {
      return _hotSpot;
    }

  private:
    StyleCursorImage(Ref<StyleImage>, Maybe<PointI>, css::computed::Url) noexcept;

    KRYS_NODISCARD ImageCandidate ChooseImage(const Document &) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_STYLE_IMAGE(StyleCursorImage, IsCursorImage)
