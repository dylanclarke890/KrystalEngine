#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `ideograph-alpha || ideograph-numeric`.
  struct TextAutospaceKeywords
  {
    Maybe<keywords::IdeographAlpha> IdeographAlpha;
    Maybe<keywords::IdeographNumeric> IdeographNumeric;

    KRYS_NODISCARD bool operator==(const TextAutospaceKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TextAutospaceKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.IdeographAlpha;
    }
    else if constexpr (I == 1)
    {
      return value.IdeographNumeric;
    }
  }

  // <'text-autospace'> = normal | auto | no-autospace | [ ideograph-alpha || ideograph-numeric ]
  // https://drafts.csswg.org/css-text-4/#propdef-text-autospace
  struct TextAutospace
  {
    Variant<keywords::Normal, keywords::Auto, keywords::NoAutospace, TextAutospaceKeywords> Value;

    KRYS_NODISCARD bool operator==(const TextAutospace &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TextAutospace, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::TextAutospaceKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in TextAutospace.cpp.
  extern template struct SpecifiedType<specified::TextAutospace>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextAutospaceKeywords, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextAutospace);
