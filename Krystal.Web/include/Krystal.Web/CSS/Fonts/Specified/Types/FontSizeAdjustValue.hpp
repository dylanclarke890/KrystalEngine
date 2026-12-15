#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontSizeAdjustMetric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief A metric (left out for ex-height, the default) and its value.
  struct FontSizeAdjustValue
  {
    Maybe<FontSizeAdjustMetric> Metric;
    Variant<keywords::FromFont, Number<NonNegative>> Value;

    KRYS_NODISCARD bool operator==(const FontSizeAdjustValue &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::FontSizeAdjustValue>
      : TupleShape<&specified::FontSizeAdjustValue::Metric, &specified::FontSizeAdjustValue::Value>
  {
  };

  template <>
  struct Parse<specified::FontSizeAdjustValue>
  {
    KRYS_NODISCARD Maybe<specified::FontSizeAdjustValue> operator()(TokenRange &, PropertyParserState &,
                                                                    const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::FontSizeAdjustValue> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
