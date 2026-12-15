#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'container-type'> = normal | [ [ size | inline-size ] || scroll-state ]
  /// @see https://drafts.csswg.org/css-conditional-5/#propdef-container-type
  // FIXME: Take `scroll-state`, alone or with a size.
  struct ContainerType : OneOf<keywords::Normal, keywords::Size, keywords::InlineSize>
  {
    using OneOf::OneOf;
  };
}
