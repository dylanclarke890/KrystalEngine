#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Generic/SpaceSeparatedTuple.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <scroller> = root | nearest | self
  // https://drafts.csswg.org/scroll-animations-1/#typedef-scroller
  using Scroller = Variant<keywords::Root, keywords::Nearest, keywords::Self>;

  // <scroll()> = scroll( [ <scroller> || <axis> ]? )
  // https://drafts.csswg.org/scroll-animations-1/#funcdef-scroll
  /// @brief The default scroller (`nearest`) and axis (`block`) are left out.
  using ScrollFunction =
    FunctionNotation<ValueId::Scroll, SpaceSeparatedTuple<Maybe<Scroller>, Maybe<ScrollTimelineAxis>>>;

  // <view()> = view( [ <axis> || <'view-timeline-inset'> ]? )
  // https://drafts.csswg.org/scroll-animations-1/#funcdef-view
  /// @brief The default axis (`block`) and insets (`auto`) are left out.
  using ViewFunction =
    FunctionNotation<ValueId::View,
                     SpaceSeparatedTuple<Maybe<ScrollTimelineAxis>, Maybe<ViewTimelineInsetItem>>>;

  // <single-animation-timeline> = auto | none | <dashed-ident> | <scroll()> | <view()>
  // https://drafts.csswg.org/css-animations-2/#typedef-single-animation-timeline
  struct SingleAnimationTimeline
  {
    Variant<keywords::Auto, keywords::None, CustomIdentifier, ScrollFunction, ViewFunction> Value;

    KRYS_NODISCARD bool operator==(const SingleAnimationTimeline &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleAnimationTimeline, Value);
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationTimeline> = true;

  // Instantiated in SingleAnimationTimeline.cpp.
  extern template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationTimeline>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleAnimationTimeline);
