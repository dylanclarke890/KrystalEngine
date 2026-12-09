#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `mask-size`. Unlike `background-size`, it leaves a lone length as it is.
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-size
  struct MaskSize : BackgroundSize
  {
    KRYS_NODISCARD bool operator==(const MaskSize &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::MaskSize>
  {
    KRYS_NODISCARD Maybe<specified::MaskSize> operator()(TokenRange &, PropertyParserState &,
                                                         const NumberParsingOptions &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::MaskSize> = true;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::MaskSize);
