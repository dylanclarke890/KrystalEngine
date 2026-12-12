#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Rendering/Style/StyleSelectingImage.hpp"

namespace krys::web
{
  /// @brief An `image-set()`: images at several resolutions, of which the one suiting the device is used.
  // https://drafts.csswg.org/css-images-4/#image-set-notation
  class StyleImageSet final : public StyleSelectingImage
  {
  private:
    /// @brief In the order written, for serialising.
    List<ImageCandidate> _candidates;
    /// @brief Indices into `_candidates`, from the lowest resolution to the highest.
    List<size_t> _byResolution;
    /// @brief The last choice, and the device scale factor it was made for.
    Maybe<ImageCandidate> _choice;
    float _choiceDeviceScaleFactor {0};

  public:
    /// @param byResolution The indices of @p candidates from the lowest resolution to the highest, in the
    /// order written among equal ones.
    KRYS_NODISCARD static Ref<StyleImageSet> Create(List<ImageCandidate> &&candidates,
                                                    List<size_t> &&byResolution) noexcept;

    ~StyleImageSet() noexcept override;

    KRYS_NODISCARD bool Equals(const StyleImage &) const noexcept final;

    KRYS_NODISCARD bool Equals(const StyleImageSet &) const noexcept;

    KRYS_NODISCARD css::specified::Image ToSpecified(const css::ComputedStyle &) const noexcept final;

    /// @brief The candidate for @p document's device scale factor: the lowest resolution that's at least as
    /// high, or else the highest; the invalid image if no candidate's type can be decoded.
    KRYS_NODISCARD ImageCandidate ChooseImage(const Document &document) noexcept final;

  private:
    StyleImageSet(List<ImageCandidate> &&, List<size_t> &&) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_STYLE_IMAGE(StyleImageSet, IsImageSet)
