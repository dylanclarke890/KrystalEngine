#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <length-percentage [0,∞]> | auto
  using BackgroundSizeLength = Variant<keywords::Auto, LengthPercentage<NonNegative>>;

  /// @brief The width, and the height when it's given (`background-size` gives `auto` after a lone length).
  struct BackgroundSizeLengths
  {
    BackgroundSizeLength Width;
    Maybe<BackgroundSizeLength> Height;

    KRYS_NODISCARD bool operator==(const BackgroundSizeLengths &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const BackgroundSizeLengths &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Width;
    }
    else if constexpr (I == 1)
    {
      return value.Height;
    }
  }

  // <bg-size> = [ <length-percentage [0,∞]> | auto ]{1,2} | cover | contain
  // https://drafts.csswg.org/css-backgrounds/#typedef-bg-size
  /// @brief An item of `background-size`.
  struct BackgroundSize
  {
    Variant<keywords::Cover, keywords::Contain, BackgroundSizeLengths> Value;

    KRYS_NODISCARD bool operator==(const BackgroundSize &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BackgroundSize, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::BackgroundSizeLengths>
  {
    KRYS_NODISCARD Maybe<specified::BackgroundSizeLengths> operator()(TokenRange &, PropertyParserState &,
                                                                      const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::BackgroundSize>
  {
    KRYS_NODISCARD Maybe<specified::BackgroundSize> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::BackgroundSizeLengths> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::BackgroundSize> = true;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BackgroundSizeLengths, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BackgroundSize);
