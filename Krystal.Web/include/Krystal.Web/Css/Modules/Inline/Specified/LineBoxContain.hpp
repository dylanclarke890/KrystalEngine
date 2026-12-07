#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `block || inline || font || glyphs || replaced || inline-box || initial-letter`.
  struct LineBoxContainKeywords
  {
    Maybe<keywords::Block> Block;
    Maybe<keywords::Inline> Inline;
    Maybe<keywords::Font> Font;
    Maybe<keywords::Glyphs> Glyphs;
    Maybe<keywords::Replaced> Replaced;
    Maybe<keywords::InlineBox> InlineBox;
    Maybe<keywords::InitialLetter> InitialLetter;

    KRYS_NODISCARD bool operator==(const LineBoxContainKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const LineBoxContainKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Block;
    }
    else if constexpr (I == 1)
    {
      return value.Inline;
    }
    else if constexpr (I == 2)
    {
      return value.Font;
    }
    else if constexpr (I == 3)
    {
      return value.Glyphs;
    }
    else if constexpr (I == 4)
    {
      return value.Replaced;
    }
    else if constexpr (I == 5)
    {
      return value.InlineBox;
    }
    else if constexpr (I == 6)
    {
      return value.InitialLetter;
    }
  }

  // <'-internal-line-box-contain'> = none | [ block || inline || font || glyphs || replaced || inline-box ||
  //                                   initial-letter ]
  // Not in any specification.
  struct LineBoxContain
  {
    Variant<keywords::None, LineBoxContainKeywords> Value;

    KRYS_NODISCARD bool operator==(const LineBoxContain &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(LineBoxContain, Value);
}

namespace krys::web::css
{
  // Instantiated in LineBoxContain.cpp.
  extern template struct SpecifiedType<specified::LineBoxContain>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::LineBoxContainKeywords, 7)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::LineBoxContain);
