#pragma once

#include "Krystal.Web/CSS/Masking/Specified/Types/ClipEdge.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  /// @grammar rect() = rect( [ <length> | auto ]#{4} | [ <length> | auto ]{4} )
  /// @see https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
  /// @brief Serialised with commas, whichever separation it was written with.
  struct ClipRect : Function<keywords::Rect, CommaSeparated<RectEdges<ClipEdge>>>
  {
  };
}
