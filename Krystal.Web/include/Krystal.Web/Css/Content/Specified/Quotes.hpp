#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<string> <string>`: a level's quotes.
  struct QuotePair
  {
    CSSOMString Open;
    CSSOMString Close;

    KRYS_NODISCARD bool operator==(const QuotePair &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const QuotePair &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Open;
    }
    else if constexpr (I == 1)
    {
      return value.Close;
    }
  }

  // <'quotes'> = auto | none | [ <string> <string> ]+
  // https://drafts.csswg.org/css-content-3/#propdef-quotes
  struct Quotes
  {
    Variant<keywords::Auto, keywords::None, SpaceSeparated<SmallList<QuotePair, 0>>> Value;

    KRYS_NODISCARD bool operator==(const Quotes &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Quotes, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::QuotePair> : ParseParts<specified::QuotePair>
  {
  };

  template <>
  struct Parse<specified::Quotes> : ParseParts<specified::Quotes>
  {
  };

  template <>
  struct Serialise<specified::QuotePair> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::QuotePair, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Quotes);
