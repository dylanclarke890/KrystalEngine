#pragma once

#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"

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
    CommaSeparatedList<OverrideColor> Value;

    KRYS_NODISCARD bool operator==(const OverrideColors &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(OverrideColors, Value);
}

namespace krys::web::css
{
  // Instantiated in OverrideColors.cpp, with the serialisation and visitation of the types it holds.
  extern template class TypedValue<specified::OverrideColors>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::OverrideColor, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OverrideColors);
