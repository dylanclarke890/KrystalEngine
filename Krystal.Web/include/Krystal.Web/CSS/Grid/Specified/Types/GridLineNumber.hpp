#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridLineName.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief A numbered line, of those with the name if there is one. The number is never known to be zero.
  /// @grammar [ <integer [-∞,-1]> | <integer [1,∞]> ] && <custom-ident>?
  /// @see https://drafts.csswg.org/css-grid-2/#typedef-grid-row-start-grid-line
  struct GridLineNumber
  {
    Integer<> Number;
    Markable<GridLineName> Name;

    KRYS_NODISCARD bool operator==(const GridLineNumber &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::GridLineNumber> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Shape<specified::GridLineNumber>
      : TupleShape<&specified::GridLineNumber::Number, &specified::GridLineNumber::Name>
  {
  };
}
