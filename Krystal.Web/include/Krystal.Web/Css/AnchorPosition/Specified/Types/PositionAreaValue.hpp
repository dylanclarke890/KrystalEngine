#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/AmbiguousArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/LogicalArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/PhysicalArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/SelfAmbiguousArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/SelfLogicalArea.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief A `<position-area>`: one or two keywords naming the area of the position-area grid that the box
  /// is put in. `center` and `span-all` belong to every alternative; a value of only those is ambiguous.
  // <position-area> = [
  //     [ left | center | right | span-left | span-right
  //     | x-start | x-end | span-x-start | span-x-end
  //     | self-x-start | self-x-end | span-self-x-start | span-self-x-end
  //     | span-all ]
  //     ||
  //     [ top | center | bottom | span-top | span-bottom
  //     | y-start | y-end | span-y-start | span-y-end
  //     | self-y-start | self-y-end | span-self-y-start | span-self-y-end
  //     | span-all ]
  //   |
  //     [ block-start | center | block-end | span-block-start | span-block-end | span-all ]
  //     ||
  //     [ inline-start | center | inline-end | span-inline-start | span-inline-end
  //     | span-all ]
  //   |
  //     [ self-block-start | center | self-block-end | span-self-block-start
  //     | span-self-block-end | span-all ]
  //     ||
  //     [ self-inline-start | center | self-inline-end | span-self-inline-start
  //     | span-self-inline-end | span-all ]
  //   |
  //     [ start | center | end | span-start | span-end | span-all ]{1,2}
  //   |
  //     [ self-start | center | self-end | span-self-start | span-self-end | span-all ]{1,2}
  //   ]
  // https://drafts.csswg.org/css-anchor-position-1/#typedef-position-area
  // FIXME: The spec serialises in the grammar's order, with the logical keywords in their short forms (`start
  // start`, not `block-start inline-start`); the areas' serialisers write the shortest form instead, leaving
  // out `span-all` and a repeated keyword.
  struct PositionAreaValue
      : OneOf<AmbiguousArea, PhysicalArea, LogicalArea, SelfLogicalArea, SelfAmbiguousArea>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  /// @brief Parses the alternative that its keywords other than `center` and `span-all` belong to; those
  /// two then fill whichever of its axes are left. A value of only those two is an `AmbiguousArea`.
  template <>
  struct Parse<specified::PositionAreaValue>
  {
    KRYS_NODISCARD Maybe<specified::PositionAreaValue> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };
}
