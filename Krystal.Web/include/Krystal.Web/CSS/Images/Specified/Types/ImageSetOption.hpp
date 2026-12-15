#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/Images/Specified/Types/ImageSetTypeFunction.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <image-set-option> = [ <image> | <string> ] [ <resolution> || type(<string>) ]?
  /// @see https://drafts.csswg.org/css-images-4/#typedef-image-set-option
  /// @brief A `<string>` is held as the `url()` image it names, and a missing resolution as `1x`.
  struct ImageSetOption
  {
    Image Source;
    Resolution<> Density;
    Maybe<ImageSetTypeFunction> Type;

    KRYS_NODISCARD bool operator==(const ImageSetOption &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::ImageSetOption> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Shape<specified::ImageSetOption>
      : TupleShape<&specified::ImageSetOption::Source, &specified::ImageSetOption::Density,
                   &specified::ImageSetOption::Type>
  {
  };
}
