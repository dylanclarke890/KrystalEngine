#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ScrollTimelineAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <scroller> = root | nearest | self
  // https://drafts.csswg.org/scroll-animations-1/#typedef-scroller
  struct Scroller : OneOf<keywords::Root, keywords::Nearest, keywords::Self>
  {
    using OneOf::OneOf;
  };

  // <scroll()> = scroll( [ <scroller> || <axis> ]? )
  // https://drafts.csswg.org/scroll-animations-1/#funcdef-scroll
  /// @brief The default scroller (`nearest`) and axis (`block`) are left out.
  using ScrollFunction =
    FunctionNotation<KeywordId::Scroll, SpaceSeparated<Tuple<Maybe<Scroller>, Maybe<ScrollTimelineAxis>>>>;

  // <view()> = view( [ <axis> || <'view-timeline-inset'> ]? )
  // https://drafts.csswg.org/scroll-animations-1/#funcdef-view
  /// @brief The default axis (`block`) and insets (`auto`) are left out.
  using ViewFunction =
    FunctionNotation<KeywordId::View,
                     SpaceSeparated<Tuple<Maybe<ScrollTimelineAxis>, Maybe<SingleViewTimelineInset>>>>;

  // <single-animation-timeline> = auto | none | <dashed-ident> | <scroll()> | <view()>
  // https://drafts.csswg.org/css-animations-2/#typedef-single-animation-timeline
  struct SingleAnimationTimeline
  {
    Variant<keywords::Auto, keywords::None, DashedIdentifier, ScrollFunction, ViewFunction> Value;

    KRYS_NODISCARD bool operator==(const SingleAnimationTimeline &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleAnimationTimeline, Value);
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationTimeline> = true;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleAnimationTimeline>
  {
    KRYS_NODISCARD Maybe<specified::SingleAnimationTimeline>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleAnimationTimeline);
