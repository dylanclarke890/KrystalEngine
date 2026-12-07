#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'display'> = [ <display-outside> || <display-inside> ] | <display-listitem> | <display-internal> |
  //               <display-box> | <display-legacy>
  // https://drafts.csswg.org/css-display-4/#the-display-properties
  /// @brief The shortest keyword for the value: `inline flow-root` is `inline-block`.
  // FIXME: Hold the full <display-listitem> syntax once layout supports it.
  using Display =
    Variant<keywords::Contents, keywords::None, keywords::TableCaption, keywords::TableCell,
            keywords::TableColumnGroup, keywords::TableColumn, keywords::TableHeaderGroup,
            keywords::TableFooterGroup, keywords::TableRow, keywords::TableRowGroup, keywords::RubyBase,
            keywords::RubyText, keywords::InlineBlock, keywords::InlineFlex, keywords::InlineGrid,
            keywords::InlineGridLanes, keywords::InlineTable, keywords::ListItem, keywords::Block,
            keywords::Inline, keywords::Flex, keywords::FlowRoot, keywords::Grid, keywords::GridLanes,
            keywords::Table, keywords::Ruby, keywords::BlockRuby>;
}

namespace krys::web::css
{
  // Instantiated in Display.cpp.
  extern template struct SpecifiedType<specified::Display>;
}
