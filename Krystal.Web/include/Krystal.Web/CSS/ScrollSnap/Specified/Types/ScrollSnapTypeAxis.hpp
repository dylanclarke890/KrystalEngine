#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ x | y | block | inline | both ] [ mandatory | proximity ]?`: the default, proximity, is left
  /// out.
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-type
  struct ScrollSnapTypeAxis
  {
    Variant<keywords::X, keywords::Y, keywords::Block, keywords::Inline, keywords::Both> Axis;
    Maybe<keywords::Mandatory> Strictness;

    KRYS_NODISCARD bool operator==(const ScrollSnapTypeAxis &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ScrollSnapTypeAxis>
  {
    KRYS_NODISCARD Maybe<specified::ScrollSnapTypeAxis> operator()(TokenRange &, PropertyParserState &,
                                                                   const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::ScrollSnapTypeAxis> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Shape<specified::ScrollSnapTypeAxis>
      : TupleShape<&specified::ScrollSnapTypeAxis::Axis, &specified::ScrollSnapTypeAxis::Strictness>
  {
  };
}
