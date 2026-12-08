#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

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
  struct Serialise<specified::TextEmphasisPosition> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in TextEmphasisPosition.cpp.
  extern template struct SpecifiedType<specified::TextEmphasisPosition>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextEmphasisPosition, 2)
