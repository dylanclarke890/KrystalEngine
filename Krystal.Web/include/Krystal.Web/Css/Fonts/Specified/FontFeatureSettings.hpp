#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontOpentypeTag.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief A feature and its value, left out when it's 1 (`on`).
  // <feature-tag-value> = <opentype-tag> [ <integer [0,∞]> | on | off ]?
  // https://drafts.csswg.org/css-fonts-4/#feature-tag-value
  struct FontFeatureTagValue
  {
    FontOpentypeTag Tag;
    Maybe<Integer<NonNegative>> Value;

    KRYS_NODISCARD bool operator==(const FontFeatureTagValue &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FontFeatureTagValue &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Tag;
    }
    else if constexpr (I == 1)
    {
      return value.Value;
    }
  }

  // <'font-feature-settings'> = normal | <feature-tag-value>#
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-feature-settings
  struct FontFeatureSettings : OneOf<keywords::Normal, CommaSeparated<SmallList<FontFeatureTagValue, 0>>>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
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

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontFeatureTagValue, 2)
