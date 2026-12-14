#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<integer [0,∞]> <color>`: a palette index and its absolute colour.
  struct OverrideColor : Sequence<Integer<NonNegative>, specified::Color>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Integer<NonNegative> &Index() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const specified::Color &Color() const noexcept
    {
      return Get<1>();
    }
  };

  // <'override-colors'> = [ <integer [0,∞]> <color> ]#
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-override-colors
  struct OverrideColors
  {
    CommaSeparated<SmallList<OverrideColor, 0>> Value;

    KRYS_NODISCARD bool operator==(const OverrideColors &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(OverrideColors, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OverrideColor>
  {
    KRYS_NODISCARD Maybe<specified::OverrideColor> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::OverrideColors> : ParseParts<specified::OverrideColors>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OverrideColors);
