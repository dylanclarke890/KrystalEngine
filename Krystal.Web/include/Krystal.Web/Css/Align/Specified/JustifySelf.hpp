#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief How a box is aligned in its container, in the inline axis.
  // <'justify-self'> = auto | <overflow-position>? [ normal | <self-position> | left | right ]
  //                    | stretch | <baseline-position> | anchor-center
  // https://drafts.csswg.org/css-align/#propdef-justify-self
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  struct JustifySelf
  {
    using Positioned =
      PositionalAlignment<OneOf<keywords::Normal, SelfPosition, keywords::Left, keywords::Right>>;

    OneOf<keywords::Auto, Positioned, keywords::Stretch, BaselinePosition, keywords::AnchorCenter> Value;

    KRYS_NODISCARD bool operator==(const JustifySelf &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::JustifySelf> : SingleValueTuple<&specified::JustifySelf::Value>
  {
  };

  template <>
  struct Parse<specified::JustifySelf> : ParseParts<specified::JustifySelf>
  {
  };
}
