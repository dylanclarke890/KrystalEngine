#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ capitalize | uppercase | lowercase ] || full-width || full-size-kana`.
  struct TextTransformKeywords
  {
    Maybe<Variant<keywords::Capitalize, keywords::Uppercase, keywords::Lowercase>> Case;
    Maybe<keywords::FullWidth> FullWidth;
    Maybe<keywords::FullSizeKana> FullSizeKana;

    KRYS_NODISCARD bool operator==(const TextTransformKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TextTransformKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Case;
    }
    else if constexpr (I == 1)
    {
      return value.FullWidth;
    }
    else if constexpr (I == 2)
    {
      return value.FullSizeKana;
    }
  }

  // <'text-transform'> = none | [ [ capitalize | uppercase | lowercase ] || full-width || full-size-kana ] |
  // math-auto
  // https://drafts.csswg.org/css-text-4/#propdef-text-transform
  struct TextTransform
  {
    Variant<keywords::None, keywords::MathAuto, TextTransformKeywords> Value;

    KRYS_NODISCARD bool operator==(const TextTransform &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TextTransform, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::TextTransformKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in TextTransform.cpp.
  extern template struct SpecifiedType<specified::TextTransform>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextTransformKeywords, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextTransform);
