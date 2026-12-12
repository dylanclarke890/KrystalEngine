#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief How a box is aligned in its container, in the block axis.
  // <'align-self'> = auto | <overflow-position>? [ normal | <self-position> ] | stretch | <baseline-position>
  //                  | anchor-center
  // https://drafts.csswg.org/css-align/#propdef-align-self
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  struct AlignSelf
  {
    using Positioned = PositionalAlignment<Variant<keywords::Normal, SelfPosition>>;

    Variant<keywords::Auto, Positioned, keywords::Stretch, BaselinePosition, keywords::AnchorCenter> Value;

    KRYS_NODISCARD bool operator==(const AlignSelf &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AlignSelf, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::AlignSelf> : ParseParts<specified::AlignSelf>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AlignSelf);
