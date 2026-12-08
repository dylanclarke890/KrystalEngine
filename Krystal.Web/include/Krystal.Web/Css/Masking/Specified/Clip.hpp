#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedRectEdges.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <length> | auto
  using ClipEdge = Variant<keywords::Auto, Length<>>;

  // rect() = rect( [ <length> | auto ]#{4} | [ <length> | auto ]{4} )
  // https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
  /// @brief Serialised with commas, whichever separation it was written with.
  using ClipRect = FunctionNotation<ValueId::Rect, CommaSeparatedRectEdges<ClipEdge>>;

  // <'clip'> = <rect()> | auto
  // https://drafts.csswg.org/css-masking-1/#propdef-clip
  struct Clip
  {
    Variant<keywords::Auto, ClipRect> Value;

    KRYS_NODISCARD bool operator==(const Clip &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Clip, Value);
}

namespace krys::web::css
{
  // Instantiated in Clip.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::Clip>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Clip);
