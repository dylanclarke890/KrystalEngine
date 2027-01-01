#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys::web
{
  /// @brief An image's natural dimensions, each null if the image doesn't have it.
  /// @see https://drafts.csswg.org/css-images-3/#natural-dimensions
  struct ImageNaturalDimensions
  {
    Maybe<float> Width {};
    Maybe<float> Height {};

    /// @brief The natural aspect ratio as a width and height; empty when there's none.
    SizeF Ratio {};

    /// @brief How large the image is when only @p width or @p height is given, or neither, by CSS's default
    /// sizing algorithm: @p defaultSize gives what neither those nor its natural dimensions do.
    /// @see https://drafts.csswg.org/css-images-3/#default-sizing
    KRYS_NODISCARD SizeF SizeFor(Maybe<float> width, Maybe<float> height, SizeF defaultSize) const noexcept;

    /// @brief The largest size at its ratio that fits in @p area, or @p area if it has none.
    /// @see https://drafts.csswg.org/css-images-3/#cover-contain
    KRYS_NODISCARD SizeF ContainedIn(SizeF area) const noexcept;

    /// @brief The smallest size at its ratio that covers @p area, or @p area if it has none.
    /// @see https://drafts.csswg.org/css-images-3/#cover-contain
    KRYS_NODISCARD SizeF Covering(SizeF area) const noexcept;

    KRYS_NODISCARD ImageNaturalDimensions ScaledBy(float scale) const noexcept;

    KRYS_NODISCARD bool operator==(const ImageNaturalDimensions &) const noexcept = default;
  };
}
