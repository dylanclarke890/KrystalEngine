#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Pair.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief A palette index and its absolute colour.
  /// @grammar <integer [0,∞]> <color>
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-override-colors
  struct OverrideColor : Pair<Integer<NonNegative>, specified::Color>
  {
    using Pair::Pair;

    KRYS_NODISCARD const Integer<NonNegative> &Index() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const specified::Color &Color() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OverrideColor>
  {
    KRYS_NODISCARD Maybe<specified::OverrideColor> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };
}
