#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'scrollbar-gutter'> = auto | stable && both-edges?
  // https://drafts.csswg.org/css-overflow-3/#propdef-scrollbar-gutter
  struct ScrollbarGutter
  {
    Variant<keywords::Auto, keywords::Stable, SpaceSeparatedTuple<keywords::Stable, keywords::BothEdges>>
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
