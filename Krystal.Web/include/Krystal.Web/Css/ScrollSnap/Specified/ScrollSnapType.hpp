#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ x | y | block | inline | both ] [ mandatory | proximity ]?`: the default, proximity, is left
  /// out.
  struct ScrollSnapTypeAxis
  {
    Variant<keywords::X, keywords::Y, keywords::Block, keywords::Inline, keywords::Both> Axis;
    Maybe<keywords::Mandatory> Strictness;

    KRYS_NODISCARD bool operator==(const ScrollSnapTypeAxis &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ScrollSnapTypeAxis &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Axis;
    }
    else if constexpr (I == 1)
    {
      return value.Strictness;
    }
  }

  // <'scroll-snap-type'> = none | [ x | y | block | inline | both ] [ mandatory | proximity ]?
  // https://drafts.csswg.org/css-scroll-snap-1/#scroll-snap-type
  struct ScrollSnapType
  {
    Variant<keywords::None, ScrollSnapTypeAxis> Value;

    KRYS_NODISCARD bool operator==(const ScrollSnapType &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ScrollSnapType, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ScrollSnapTypeAxis>
  {
    KRYS_NODISCARD Maybe<specified::ScrollSnapTypeAxis> operator()(TokenRange &, PropertyParserState &,
                                                                   const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::ScrollSnapType> : ParseParts<specified::ScrollSnapType>
  {
  };

  template <>
  struct Serialise<specified::ScrollSnapTypeAxis> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ScrollSnapTypeAxis, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ScrollSnapType);
