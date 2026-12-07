#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"

namespace krys::web::css::specified
{
  // <'border-image'> = <'border-image-source'> || <'border-image-slice'> [ / <'border-image-width'> |
  //                    / <'border-image-width'>? / <'border-image-outset'> ]? || <'border-image-repeat'>
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image
  /// @brief Also `mask-border`'s value. Each part is null when it's left out; a width or outset needs a
  /// slice.
  struct BorderImage
  {
    Maybe<ImageOrNone> Source;
    Maybe<BorderImageSlice> Slice;
    Maybe<BorderImageWidth> Width;
    Maybe<BorderImageOutset> Outset;
    Maybe<BorderImageRepeat> Repeat;

    KRYS_NODISCARD bool operator==(const BorderImage &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const BorderImage &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Source;
    }
    else if constexpr (I == 1)
    {
      return value.Slice;
    }
    else if constexpr (I == 2)
    {
      return value.Width;
    }
    else if constexpr (I == 3)
    {
      return value.Outset;
    }
    else if constexpr (I == 4)
    {
      return value.Repeat;
    }
  }
}

namespace krys::web::css
{
  /// @brief `source slice / width / outset repeat`, without the parts left out (`slice / / outset` without a
  /// width).
  template <>
  struct Serialiser<specified::BorderImage>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::BorderImage &value) noexcept;
  };

  // Instantiated in BorderImage.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::BorderImage>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BorderImage, 5)
