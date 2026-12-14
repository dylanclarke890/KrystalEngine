#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <scroller> = root | nearest | self
  // https://drafts.csswg.org/scroll-animations-1/#typedef-scroller
  struct Scroller : OneOf<keywords::Root, keywords::Nearest, keywords::Self>
  {
    using OneOf::OneOf;
  };

  /// @brief `[ <scroller> || <axis> ]?`, without the default scroller (`nearest`) and axis (`block`).
  struct ScrollFunctionParameters : AnyOf<Scroller, ScrollTimelineAxis>
  {
    using AnyOf::AnyOf;
  };

  // <scroll()> = scroll( [ <scroller> || <axis> ]? )
  // https://drafts.csswg.org/scroll-animations-1/#funcdef-scroll
  struct ScrollFunction : FunctionNotation<KeywordId::Scroll, ScrollFunctionParameters>
  {
  };

  /// @brief `[ <axis> || <'view-timeline-inset'> ]?`, without the default axis (`block`) and insets (`auto`).
  struct ViewFunctionParameters : AnyOf<ScrollTimelineAxis, SingleViewTimelineInset>
  {
    using AnyOf::AnyOf;
  };

  // <view()> = view( [ <axis> || <'view-timeline-inset'> ]? )
  // https://drafts.csswg.org/scroll-animations-1/#funcdef-view
  struct ViewFunction : FunctionNotation<KeywordId::View, ViewFunctionParameters>
  {
  };

  // <single-animation-timeline> = auto | none | <dashed-ident> | <scroll()> | <view()>
  // https://drafts.csswg.org/css-animations-2/#typedef-single-animation-timeline
  struct SingleAnimationTimeline
      : OneOf<keywords::Auto, keywords::None, DashedIdentifier, ScrollFunction, ViewFunction>
  {
    using OneOf::OneOf;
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

  template <>
  struct Parse<specified::ViewFunctionParameters>
  {
    KRYS_NODISCARD Maybe<specified::ViewFunctionParameters> operator()(TokenRange &, PropertyParserState &,
                                                                       const NumberParsingOptions &) noexcept;
  };
}
