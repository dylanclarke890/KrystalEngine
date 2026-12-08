#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  // <length> | auto
  using ClipEdge = Variant<keywords::Auto, Length<>>;

  // rect() = rect( [ <length> | auto ]#{4} | [ <length> | auto ]{4} )
  // https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
  /// @brief Serialised with commas, whichever separation it was written with.
  using ClipRect = FunctionNotation<ValueId::Rect, CommaSeparated<RectEdges<ClipEdge>>>;

  // <'clip'> = <rect()> | auto
  // https://drafts.csswg.org/css-masking-1/#propdef-clip
  struct Clip
  {
    Variant<keywords::Auto, ClipRect> Value;

    KRYS_NODISCARD bool operator==(const Clip &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(Clip, Value);
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::Clip);
