#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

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
  struct ScrollbarColor : OneOf<keywords::Auto, ScrollbarColorParts>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ScrollbarColorParts> : ParseParts<specified::ScrollbarColorParts>
  {
  };

  template <>
  struct Serialise<specified::ScrollbarColorParts> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ScrollbarColorParts, 2)
