#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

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
  /// @brief An item of `background-size` or `mask-size`.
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
  struct Serialise<specified::BackgroundSizeLengths> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::BackgroundSize> = true;

  // Instantiated in BackgroundSize.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<CommaSeparated<SmallList<specified::BackgroundSize, 0>>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BackgroundSizeLengths, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BackgroundSize);
