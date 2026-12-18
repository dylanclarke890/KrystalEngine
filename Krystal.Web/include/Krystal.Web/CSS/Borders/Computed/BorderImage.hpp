#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageSlice.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageSource.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageWidth.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of the longhands of `border-image`.
  /// @see https://drafts.csswg.org/css-backgrounds-3/#propdef-border-image
  struct BorderImage
  {
    BorderImageSource Source {InitialBorderImageSource()};
    BorderImageSlice Slice {InitialBorderImageSlice()};
    BorderImageWidth Width {InitialBorderImageWidth()};
    BorderImageOutset Outset {InitialBorderImageOutset()};
    BorderImageRepeat Repeat {InitialBorderImageRepeat()};

    KRYS_NODISCARD bool operator==(const BorderImage &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::BorderImage>
  {
    void operator()(StringBuilder &builder, const computed::BorderImage &value,
                    const ComputedStyle &style) noexcept;
  };
}
