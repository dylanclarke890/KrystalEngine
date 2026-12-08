#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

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
  extern template struct SpecifiedType<specified::ImageOrNone>;
  extern template struct SpecifiedType<CommaSeparated<SmallList<specified::ImageOrNone, 0>>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ImageOrNone);
