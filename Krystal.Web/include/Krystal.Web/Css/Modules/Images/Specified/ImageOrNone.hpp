#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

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

  // Instantiated in ImageOrNone.cpp, with the serialisation and visitation of the types it holds.
  extern template class TypedValue<specified::ImageOrNone>;
  extern template class TypedValue<CommaSeparatedList<specified::ImageOrNone>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ImageOrNone);
