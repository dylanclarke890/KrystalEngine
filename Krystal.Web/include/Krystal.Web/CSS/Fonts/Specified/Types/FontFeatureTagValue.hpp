#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontOpentypeTag.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief A feature and its value, left out when it's 1 (`on`).
  /// @grammar <feature-tag-value> = <opentype-tag> [ <integer [0,∞]> | on | off ]?
  /// @see https://drafts.csswg.org/css-fonts-4/#feature-tag-value
  struct FontFeatureTagValue
  {
    FontOpentypeTag Tag;
    Maybe<Integer<NonNegative>> Value;

    KRYS_NODISCARD bool operator==(const FontFeatureTagValue &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::FontFeatureTagValue>
      : TupleShape<&specified::FontFeatureTagValue::Tag, &specified::FontFeatureTagValue::Value>
  {
  };

  template <>
  struct Parse<specified::FontFeatureTagValue>
  {
    KRYS_NODISCARD Maybe<specified::FontFeatureTagValue> operator()(TokenRange &, PropertyParserState &,
                                                                    const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::FontFeatureTagValue> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
