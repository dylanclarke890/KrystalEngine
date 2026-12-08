#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // <'scrollbar-gutter'> = auto | stable && both-edges?
  // https://drafts.csswg.org/css-overflow-3/#propdef-scrollbar-gutter
  struct ScrollbarGutter
  {
    Variant<keywords::Auto, keywords::Stable,
            SpaceSeparated<std::tuple<keywords::Stable, keywords::BothEdges>>>
      Value;

    KRYS_NODISCARD bool operator==(const ScrollbarGutter &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ScrollbarGutter, Value);
}

namespace krys::web::css
{
  // Instantiated in ScrollbarGutter.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::ScrollbarGutter>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ScrollbarGutter);
