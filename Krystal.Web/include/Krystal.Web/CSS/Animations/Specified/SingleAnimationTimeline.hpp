#pragma once

#include "Krystal.Web/CSS/ScrollAnimations/Specified/Types/ScrollFunction.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/Types/ViewFunction.hpp"
#include "Krystal.Web/CSS/Values/Generic/Indirect.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `view()` is held on the heap: its insets would make every timeline several times bigger.
  /// @grammar <single-animation-timeline> = auto | none | <dashed-ident> | <scroll()> | <view()>
  /// @see https://drafts.csswg.org/css-animations-2/#typedef-single-animation-timeline
  struct SingleAnimationTimeline
      : OneOf<keywords::Auto, keywords::None, DashedIdentifier, ScrollFunction, Indirect<ViewFunction>>
  {
    using OneOf::OneOf;
  };
}
