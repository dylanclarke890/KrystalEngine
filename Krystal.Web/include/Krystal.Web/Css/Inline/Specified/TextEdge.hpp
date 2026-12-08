#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  // [ text | cap | ex | ideographic | ideographic-ink ]
  using TextEdgeOver =
    Variant<keywords::Text, keywords::Cap, keywords::Ex, keywords::Ideographic, keywords::IdeographicInk>;

  // [ text | alphabetic | ideographic | ideographic-ink ]
  using TextEdgeUnder =
    Variant<keywords::Text, keywords::Alphabetic, keywords::Ideographic, keywords::IdeographicInk>;

  // <text-edge> = [ text | cap | ex | ideographic | ideographic-ink ]
  //               [ text | alphabetic | ideographic | ideographic-ink ]?
  // https://drafts.csswg.org/css-inline-3/#typedef-text-edge
  /// @brief The over edge, and the under edge when it isn't the one the over edge implies (text for cap and
  /// ex, otherwise the same keyword).
  struct TextEdge
  {
    TextEdgeOver Over;
    Maybe<TextEdgeUnder> Under;

    KRYS_NODISCARD bool operator==(const TextEdge &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TextEdge &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Over;
    }
    else if constexpr (I == 1)
    {
      return value.Under;
    }
  }

  // <'text-box-edge'> = auto | <text-edge>
  // https://drafts.csswg.org/css-inline-3/#propdef-text-box-edge
  struct TextBoxEdge
  {
    Variant<keywords::Auto, TextEdge> Value;

    KRYS_NODISCARD bool operator==(const TextBoxEdge &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TextBoxEdge, Value);

  // <'line-fit-edge'> = leading | <text-edge>
  // https://drafts.csswg.org/css-inline-3/#propdef-line-fit-edge
  struct LineFitEdge
  {
    Variant<keywords::Leading, TextEdge> Value;

    KRYS_NODISCARD bool operator==(const LineFitEdge &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(LineFitEdge, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::TextEdge> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in TextEdge.cpp, with the serialisation and visitation of the types they hold.
  extern template struct SpecifiedType<specified::TextBoxEdge>;
  extern template struct SpecifiedType<specified::LineFitEdge>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextEdge, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextBoxEdge);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::LineFitEdge);
