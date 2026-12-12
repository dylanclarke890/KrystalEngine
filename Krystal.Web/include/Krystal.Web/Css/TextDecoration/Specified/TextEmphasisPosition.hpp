#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'text-emphasis-position'> = [ over | under ] && [ right | left ]?
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-position
  /// @brief `text-emphasis-position`'s value: the side is kept when given.
  struct TextEmphasisPosition
  {
    Variant<keywords::Over, keywords::Under> Vertical;
    Maybe<Variant<keywords::Right, keywords::Left>> Horizontal;

    KRYS_NODISCARD bool operator==(const TextEmphasisPosition &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TextEmphasisPosition &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Vertical;
    }
    else if constexpr (I == 1)
    {
      return value.Horizontal;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextEmphasisPosition>
  {
    KRYS_NODISCARD Maybe<specified::TextEmphasisPosition> operator()(TokenRange &, PropertyParserState &,
                                                                     const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::TextEmphasisPosition> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextEmphasisPosition, 2)
