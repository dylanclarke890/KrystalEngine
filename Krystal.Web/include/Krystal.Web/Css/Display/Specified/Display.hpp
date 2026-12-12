#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief The keywords a `display` can be, as the shortest one for the value.
  using DisplayKeyword =
    Variant<keywords::Contents, keywords::None, keywords::TableCaption, keywords::TableCell,
            keywords::TableColumnGroup, keywords::TableColumn, keywords::TableHeaderGroup,
            keywords::TableFooterGroup, keywords::TableRow, keywords::TableRowGroup, keywords::RubyBase,
            keywords::RubyText, keywords::InlineBlock, keywords::InlineFlex, keywords::InlineGrid,
            keywords::InlineGridLanes, keywords::InlineTable, keywords::ListItem, keywords::Block,
            keywords::Inline, keywords::Flex, keywords::FlowRoot, keywords::Grid, keywords::GridLanes,
            keywords::Table, keywords::Ruby, keywords::BlockRuby>;

  // <'display'> = [ <display-outside> || <display-inside> ] | <display-listitem> | <display-internal> |
  //               <display-box> | <display-legacy>
  // https://drafts.csswg.org/css-display-4/#the-display-properties
  /// @brief The shortest keyword for the value: `inline flow-root` is `inline-block`.
  // FIXME: Hold the full <display-listitem> syntax once layout supports it.
  struct Display
  {
    DisplayKeyword Value;

    KRYS_NODISCARD bool operator==(const Display &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Display, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Display>
  {
    KRYS_NODISCARD Maybe<specified::Display> operator()(TokenRange &, PropertyParserState &,
                                                        const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Display);
