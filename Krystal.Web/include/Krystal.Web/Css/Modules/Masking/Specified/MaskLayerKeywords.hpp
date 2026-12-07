#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <compositing-operator> = add | subtract | intersect | exclude
  // https://drafts.csswg.org/css-masking-1/#typedef-compositing-operator
  using MaskComposite = Variant<keywords::Add, keywords::Subtract, keywords::Intersect, keywords::Exclude>;

  // <masking-mode> = alpha | luminance | match-source
  // https://drafts.csswg.org/css-masking-1/#typedef-masking-mode
  using MaskMode = Variant<keywords::Alpha, keywords::Luminance, keywords::MatchSource>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::MaskComposite> = true;

  template <>
  constexpr inline bool IsListItem<specified::MaskMode> = true;

  // Instantiated in MaskLayerKeywords.cpp.
  extern template class TypedValue<specified::MaskComposite>;
  extern template class TypedValue<CommaSeparatedList<specified::MaskComposite>>;
  extern template class TypedValue<specified::MaskMode>;
  extern template class TypedValue<CommaSeparatedList<specified::MaskMode>>;
}
