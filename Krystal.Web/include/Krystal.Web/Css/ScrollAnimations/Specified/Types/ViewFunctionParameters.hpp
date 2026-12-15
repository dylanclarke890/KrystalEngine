#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief `<axis> || <'view-timeline-inset'>`, without the default axis (`block`) and insets (`auto`).
  struct ViewFunctionParameters : AnyOf<ScrollTimelineAxis, SingleViewTimelineInset>
  {
    using AnyOf::AnyOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ViewFunctionParameters>
  {
    KRYS_NODISCARD Maybe<specified::ViewFunctionParameters> operator()(TokenRange &, PropertyParserState &,
                                                                       const NumberParsingOptions &) noexcept;
  };
}
