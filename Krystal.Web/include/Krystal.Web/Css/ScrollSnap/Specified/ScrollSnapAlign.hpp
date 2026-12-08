#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  // [ none | start | end | center ]
  using ScrollSnapAxisAlign = Variant<keywords::None, keywords::Start, keywords::End, keywords::Center>;

  // <'scroll-snap-align'> = [ none | start | end | center ]{1,2}
  // https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-align
  /// @brief The block axis's alignment, then the inline axis's (the block axis's when left out).
  using ScrollSnapAlign = SpaceSeparated<Coalescing<Array<ScrollSnapAxisAlign, 2>>>;
}

namespace krys::web::css
{
  // Instantiated in ScrollSnapAlign.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::ScrollSnapAlign>;
}
