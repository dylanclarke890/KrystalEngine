#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/PathFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'d'> = none | <path()>
  // https://svgwg.org/svg2-draft/paths.html#TheDProperty
  struct SVGPathData
  {
    Variant<keywords::None, PathFunction> Value;

    KRYS_NODISCARD bool operator==(const SVGPathData &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SVGPathData, Value);
}

namespace krys::web::css
{
  // Instantiated in SVGPathData.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::SVGPathData>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SVGPathData);
