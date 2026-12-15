#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/OverrideColor.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'override-colors'> = [ <integer [0,∞]> <color> ]#
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-override-colors
  struct OverrideColors
  {
    CommaSeparated<SmallList<OverrideColor, 0>> Value;

    KRYS_NODISCARD bool operator==(const OverrideColors &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::OverrideColors> : TupleShape<&specified::OverrideColors::Value>
  {
  };

  template <>
  struct Parse<specified::OverrideColors> : ParseParts<specified::OverrideColors>
  {
  };
}
