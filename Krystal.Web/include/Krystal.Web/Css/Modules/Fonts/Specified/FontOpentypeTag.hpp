#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Text/FontTag.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"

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
  struct Serialiser<specified::FontOpentypeTag>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::FontOpentypeTag &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::FontOpentypeTag>
  {
    void operator()(ComputedStyleDependencies &, const specified::FontOpentypeTag &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::FontOpentypeTag>
  {
    KRYS_NODISCARD constexpr IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                                                        const specified::FontOpentypeTag &) noexcept
    {
      return IterationStatus::Continue;
    }
  };
}
