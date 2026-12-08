#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontOpentypeTag.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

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
  using FontFeatureSettings = Variant<keywords::Normal, CommaSeparated<SmallList<FontFeatureTagValue, 0>>>;
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::FontFeatureTagValue> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontFeatureTagValue, 2)

namespace krys::web::css
{
  // Instantiated in FontFeatureSettings.cpp.
  extern template struct SpecifiedType<specified::FontFeatureSettings>;
}
