#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  // <urange>
  /// @brief The code points from @p From to @p To, inclusive.
  /// @see https://drafts.csswg.org/css-syntax-3/#urange-syntax
  struct UnicodeRange
  {
    char32 From;
    char32 To;

    KRYS_NODISCARD bool operator==(const UnicodeRange &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::UnicodeRange>
  {
    KRYS_NODISCARD Maybe<specified::UnicodeRange> operator()(TokenRange &, PropertyParserState &,
                                                             const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::UnicodeRange>
  {
    void operator()(StringBuilder &builder, const specified::UnicodeRange &value) noexcept;
  };

  template <>
  struct CollectDependencies<specified::UnicodeRange>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::UnicodeRange &) noexcept
    {
    }
  };
}
