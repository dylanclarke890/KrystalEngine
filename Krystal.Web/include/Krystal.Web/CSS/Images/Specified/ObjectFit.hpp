#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'object-fit'> = fill | contain | cover | none | scale-down
  /// @see https://drafts.csswg.org/css-images-3/#propdef-object-fit
  // FIXME: Take css-images-4's `fill | none | [ contain | cover ] || scale-down`.
  struct ObjectFit
      : OneOf<keywords::Fill, keywords::Contain, keywords::Cover, keywords::None, keywords::ScaleDown>
  {
    using OneOf::OneOf;
  };
}
