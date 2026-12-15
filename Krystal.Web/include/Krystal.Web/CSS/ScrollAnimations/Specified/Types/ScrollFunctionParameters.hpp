#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/Types/Scroller.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief `<scroller> || <axis>`, without the default scroller (`nearest`) and axis (`block`).
  struct ScrollFunctionParameters : AnyOf<Scroller, ScrollTimelineAxis>
  {
    using AnyOf::AnyOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ScrollFunctionParameters>
  {
    KRYS_NODISCARD Maybe<specified::ScrollFunctionParameters>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}
