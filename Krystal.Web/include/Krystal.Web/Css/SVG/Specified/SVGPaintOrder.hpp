#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  using PaintOrderKeyword = Variant<keywords::Fill, keywords::Stroke, keywords::Markers>;

  /// @brief The first of the order, and the second when it isn't the one that follows the first by default;
  /// the rest follow in the default order (fill, stroke, markers).
  struct SVGPaintOrderKeywords
  {
    PaintOrderKeyword First;
    Maybe<PaintOrderKeyword> Second;

    KRYS_NODISCARD bool operator==(const SVGPaintOrderKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const SVGPaintOrderKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.First;
    }
    else if constexpr (I == 1)
    {
      return value.Second;
    }
  }

  // <'paint-order'> = normal | [ fill || stroke || markers ]
  // https://svgwg.org/svg2-draft/painting.html#PaintOrderProperty
  struct SVGPaintOrder
  {
    Variant<keywords::Normal, SVGPaintOrderKeywords> Value;

    KRYS_NODISCARD bool operator==(const SVGPaintOrder &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SVGPaintOrder, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SVGPaintOrder>
  {
    KRYS_NODISCARD Maybe<specified::SVGPaintOrder> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::SVGPaintOrderKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SVGPaintOrderKeywords, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SVGPaintOrder);
