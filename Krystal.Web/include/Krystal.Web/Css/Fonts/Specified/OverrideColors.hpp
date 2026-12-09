#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<integer [0,∞]> <color>`: a palette index and its absolute colour.
  struct OverrideColor
  {
    Integer<NonNegative> Index;
    css::specified::Color Color;

    KRYS_NODISCARD bool operator==(const OverrideColor &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const OverrideColor &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Index;
    }
    else if constexpr (I == 1)
    {
      return value.Color;
    }
  }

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

  template <>
  struct Serialise<specified::OverrideColor> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::OverrideColor, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OverrideColors);
