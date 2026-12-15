#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/ImageSetOption.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <image-set()> = image-set( <image-set-option># )
  /// @see https://drafts.csswg.org/css-images-4/#funcdef-image-set
  struct ImageSet
  {
    CommaSeparated<SmallList<ImageSetOption, 0>> Options;

    KRYS_NODISCARD bool operator==(const ImageSet &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::ImageSet> : TupleShape<&specified::ImageSet::Options>
  {
  };
}
