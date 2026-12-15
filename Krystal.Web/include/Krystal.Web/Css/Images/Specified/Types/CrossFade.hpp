#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/CrossFadeImage.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar cross-fade() = cross-fade( <cf-image># )
  /// @see https://drafts.csswg.org/css-images-4/#funcdef-cross-fade
  struct CrossFade
  {
    CommaSeparated<SmallList<CrossFadeImage, 0>> Images;

    KRYS_NODISCARD bool operator==(const CrossFade &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CrossFade> : ParseParts<specified::CrossFade>
  {
  };

  template <>
  struct Shape<specified::CrossFade> : TupleShape<&specified::CrossFade::Images>
  {
  };
}
