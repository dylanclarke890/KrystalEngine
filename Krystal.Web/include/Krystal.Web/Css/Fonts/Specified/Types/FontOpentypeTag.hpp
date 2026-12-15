#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Text/FontTag.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @grammar <opentype-tag> = <string>
  /// @see https://drafts.csswg.org/css-fonts-4/#typedef-opentype-tag
  struct FontOpentypeTag
  {
    text::FontTag Value;

    KRYS_NODISCARD constexpr bool operator==(const FontOpentypeTag &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontOpentypeTag>
  {
    KRYS_NODISCARD Maybe<specified::FontOpentypeTag> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::FontOpentypeTag>
  {
    void operator()(StringBuilder &builder, const specified::FontOpentypeTag &value) noexcept;
  };

  template <>
  struct CollectDependencies<specified::FontOpentypeTag>
  {
    void operator()(ComputedStyleDependencies &, const specified::FontOpentypeTag &) noexcept
    {
    }
  };
}
