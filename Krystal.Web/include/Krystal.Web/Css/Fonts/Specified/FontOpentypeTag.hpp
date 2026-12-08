#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Text/FontTag.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  // <opentype-tag> = <string>
  // https://drafts.csswg.org/css-fonts-4/#typedef-opentype-tag
  struct FontOpentypeTag
  {
    text::FontTag Value;

    KRYS_NODISCARD constexpr bool operator==(const FontOpentypeTag &) const noexcept = default;
  };
}

namespace krys::web::css
{
  template <>
  struct traits::Serialise<specified::FontOpentypeTag>
  {
    void operator()(StringBuilder &builder, const specified::FontOpentypeTag &value) noexcept;
  };

  template <>
  struct traits::CollectDependencies<specified::FontOpentypeTag>
  {
    void operator()(ComputedStyleDependencies &, const specified::FontOpentypeTag &) noexcept
    {
    }
  };
}
