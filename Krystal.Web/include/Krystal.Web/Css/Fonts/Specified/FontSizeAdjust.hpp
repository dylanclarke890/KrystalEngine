#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // [ ex-height | cap-height | ch-width | ic-width | ic-height ]
  using FontSizeAdjustMetric = Variant<keywords::ExHeight, keywords::CapHeight, keywords::ChWidth,
                                       keywords::IcWidth, keywords::IcHeight>;

  /// @brief A metric (left out for ex-height, the default) and its value.
  struct FontSizeAdjustValue
  {
    Maybe<FontSizeAdjustMetric> Metric;
    Variant<keywords::FromFont, Number<NonNegative>> Value;

    KRYS_NODISCARD bool operator==(const FontSizeAdjustValue &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FontSizeAdjustValue &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Metric;
    }
    else if constexpr (I == 1)
    {
      return value.Value;
    }
  }

  // <'font-size-adjust'> = none | [ ex-height | cap-height | ch-width | ic-width | ic-height ]?
  //                        [ from-font | <number [0,∞]> ]
  // https://drafts.csswg.org/css-fonts-5/#propdef-font-size-adjust
  struct FontSizeAdjust
  {
    Variant<keywords::None, FontSizeAdjustValue> Value;

    KRYS_NODISCARD bool operator==(const FontSizeAdjust &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontSizeAdjust, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::FontSizeAdjustValue> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontSizeAdjustValue, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontSizeAdjust);
