#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseAnyOrder.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ size | inline-size ] || layout || style || paint`.
  struct ContainKeywords
  {
    Maybe<Variant<keywords::Size, keywords::InlineSize>> Size;
    Maybe<keywords::Layout> Layout;
    Maybe<keywords::Style> Style;
    Maybe<keywords::Paint> Paint;

    KRYS_NODISCARD bool operator==(const ContainKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ContainKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Size;
    }
    else if constexpr (I == 1)
    {
      return value.Layout;
    }
    else if constexpr (I == 2)
    {
      return value.Style;
    }
    else if constexpr (I == 3)
    {
      return value.Paint;
    }
  }

  // <'contain'> = none | strict | content | [ [ size | inline-size ] || layout || style || paint ]
  // https://drafts.csswg.org/css-contain-3/#contain-property
  struct Contain
  {
    Variant<keywords::None, keywords::Strict, keywords::Content, ContainKeywords> Value;

    KRYS_NODISCARD bool operator==(const Contain &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Contain, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ContainKeywords> : ParseAnyOrder<specified::ContainKeywords>
  {
  };

  template <>
  struct Parse<specified::Contain> : ParseParts<specified::Contain>
  {
  };

  template <>
  struct Serialise<specified::ContainKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ContainKeywords, 4)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Contain);
