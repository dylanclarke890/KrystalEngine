#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridLineName.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief A number of lines to span (left out when it's 1 and there's a name), of those with the name if
  /// there is one. One of them is set.
  /// @grammar span && [ <integer [1,∞]> || <custom-ident> ]
  /// @see https://drafts.csswg.org/css-grid-2/#typedef-grid-row-start-grid-line
  struct GridLineSpan
  {
    keywords::Span Span;
    Markable<Integer<>> Number;
    Markable<GridLineName> Name;

    KRYS_NODISCARD bool operator==(const GridLineSpan &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::GridLineSpan> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Shape<specified::GridLineSpan>
      : TupleShape<&specified::GridLineSpan::Span, &specified::GridLineSpan::Number,
                   &specified::GridLineSpan::Name>
  {
  };
}
