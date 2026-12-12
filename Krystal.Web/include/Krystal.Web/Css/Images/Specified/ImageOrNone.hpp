#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // none | <image>
  /// @brief `list-style-image`'s, `border-image-source`'s and `mask-border-source`'s value.
  struct ImageOrNone
  {
    Variant<keywords::None, Image> Value;

    KRYS_NODISCARD bool operator==(const ImageOrNone &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ImageOrNone, Value);
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::ImageOrNone> = true;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ImageOrNone> : ParseParts<specified::ImageOrNone>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ImageOrNone);
