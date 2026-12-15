#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/CSS/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'border-image'> = <'border-image-source'> || <'border-image-slice'> [ / <'border-image-width'> | / <'border-image-width'>? / <'border-image-outset'> ]? || <'border-image-repeat'>
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image
  /// @brief The parts of the `border-image` and `mask-border` shorthands, which parsing them gives. Each is
  /// null when it's left out; a width or outset needs a slice.
  struct BorderImage
  {
    Maybe<ImageOrNone> Source;
    Maybe<BorderImageSlice> Slice;
    Maybe<BorderImageWidth> Width;
    Maybe<BorderImageOutset> Outset;
    Maybe<BorderImageRepeat> Repeat;

    KRYS_NODISCARD bool operator==(const BorderImage &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief `source slice / width / outset repeat`, without the parts left out (`slice / / outset` without a
  /// width).
  template <>
  struct Serialise<specified::BorderImage>
  {
    void operator()(StringBuilder &builder, const specified::BorderImage &value) noexcept;
  };
}
