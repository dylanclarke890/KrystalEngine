#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct PaintOrderKeyword : OneOf<keywords::Fill, keywords::Stroke, keywords::Markers>
  {
    using OneOf::OneOf;
  };

  /// @brief The first of the order, and the second when it isn't the one that follows the first by default;
  /// the rest follow in the default order (fill, stroke, markers).
  struct PaintOrderKeywords
  {
    PaintOrderKeyword First;
    Maybe<PaintOrderKeyword> Second;

    KRYS_NODISCARD bool operator==(const PaintOrderKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const PaintOrderKeywords &value) noexcept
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
  struct PaintOrder
  {
    Variant<keywords::Normal, PaintOrderKeywords> Value;

    KRYS_NODISCARD bool operator==(const PaintOrder &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PaintOrder, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::PaintOrder>
  {
    KRYS_NODISCARD Maybe<specified::PaintOrder> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::PaintOrderKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::PaintOrderKeywords, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PaintOrder);
