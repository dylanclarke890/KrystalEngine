#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief The thumb's colour, then the track's.
  struct ScrollbarColorParts
  {
    Color Thumb;
    Color Track;

    KRYS_NODISCARD bool operator==(const ScrollbarColorParts &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ScrollbarColorParts &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Thumb;
    }
    else if constexpr (I == 1)
    {
      return value.Track;
    }
  }

  // <'scrollbar-color'> = auto | <color>{2}
  // https://drafts.csswg.org/css-scrollbars/#propdef-scrollbar-color
  struct ScrollbarColor
  {
    Variant<keywords::Auto, ScrollbarColorParts> Value;

    KRYS_NODISCARD bool operator==(const ScrollbarColor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ScrollbarColor, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::ScrollbarColorParts> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in ScrollbarColor.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::ScrollbarColor>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ScrollbarColorParts, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ScrollbarColor);
