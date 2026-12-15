#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The shortest keyword for the value: `inline flow-root` is `inline-block`.
  /// @grammar <'display'> = [ <display-outside> || <display-inside> ] | <display-listitem> | <display-internal> | <display-box> | <display-legacy>
  /// @see https://drafts.csswg.org/css-display-4/#propdef-display
  // `grid-lanes` and `inline-grid-lanes` are css-grid-3's.
  /// @see https://drafts.csswg.org/css-grid-3/#grid-lanes-containers
  // FIXME: Take `run-in`, `ruby-base-container` and `ruby-text-container`, and the full <display-listitem>
  // syntax once layout supports it; and let authors use the ruby values, which only the UA sheet can.
  // FIXME: Take MathML Core's `math` <display-inside> (`inline math`, `block math`).
  /// @see https://w3c.github.io/mathml-core/#new-display-math-value
  struct Display
      : OneOf<keywords::Contents, keywords::None, keywords::TableCaption, keywords::TableCell,
              keywords::TableColumnGroup, keywords::TableColumn, keywords::TableHeaderGroup,
              keywords::TableFooterGroup, keywords::TableRow, keywords::TableRowGroup, keywords::RubyBase,
              keywords::RubyText, keywords::InlineBlock, keywords::InlineFlex, keywords::InlineGrid,
              keywords::InlineGridLanes, keywords::InlineTable, keywords::ListItem, keywords::Block,
              keywords::Inline, keywords::Flex, keywords::FlowRoot, keywords::Grid, keywords::GridLanes,
              keywords::Table, keywords::Ruby, keywords::BlockRuby>
  {
    using OneOf::OneOf;
  };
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
