#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Animations/Computed/Animations.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style animation values", "[Style][Values][Animations]")
  {
    auto animationName = [&](utf8_stringview value)
    {
      Build(PropertyId::AnimationName, value);
      return Style.Animations()[0].GetName();
    };

    auto name = animationName(u8"slide");
    REQUIRE(name.TryKeyframesName());
    CHECK(name.TryKeyframesName()->Name == u8"slide");
    CHECK(name.TryKeyframesName()->IsIdentifier);
    CHECK(Serialised(name) == "slide");
    CHECK(animationName(u8"none").IsNone());
    // A quoted name is an identifier unless it would read as a keyword.
    auto quoted = animationName(u8"\"two words\"");
    CHECK(quoted.TryKeyframesName().value().IsIdentifier);
    auto keywordString = animationName(u8"\"none\"");
    REQUIRE(keywordString.TryKeyframesName());
    CHECK_FALSE(keywordString.TryKeyframesName()->IsIdentifier);
    CHECK(Serialised(keywordString) == "\"none\"");

    auto duration =
      ConvertFirstItem<css::computed::SingleAnimationDuration>(PropertyId::AnimationDuration, u8"2s");
    CHECK(duration.TryTime().value().Value == 2);
    CHECK(ConvertFirstItem<css::computed::SingleAnimationDuration>(PropertyId::AnimationDuration, u8"auto")
            .IsAuto());
    CHECK(ConvertFirstItem<css::computed::SingleAnimationIterationCount>(PropertyId::AnimationIterationCount,
                                                                         u8"infinite")
            .IsInfinite());
    CHECK(Serialised(ConvertFirstItem<css::computed::SingleAnimationIterationCount>(
            PropertyId::AnimationIterationCount, u8"2.5"))
          == "2.5");

    SECTION("timeline")
    {
      CHECK(ConvertFirstItem<css::computed::SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"auto")
              .IsAuto());
      CHECK(ConvertFirstItem<css::computed::SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"none")
              .IsNone());
      auto named = ConvertFirstItem<css::computed::SingleAnimationTimeline>(PropertyId::AnimationTimeline,
                                                                            u8"--scroller");
      CHECK(named.TryCustomIdentifier().value().Value == u8"--scroller");

      auto scroll = ConvertFirstItem<css::computed::SingleAnimationTimeline>(PropertyId::AnimationTimeline,
                                                                             u8"scroll(root inline)");
      REQUIRE(scroll.TryScrollFunction());
      CHECK(scroll.TryScrollFunction()->Parameters.Scroller == Scroller::Root);
      CHECK(scroll.TryScrollFunction()->Parameters.Axis == ScrollAxis::Inline);
      CHECK(Serialised(scroll) == "scroll(root inline)");
      CHECK(Serialised(ConvertFirstItem<css::computed::SingleAnimationTimeline>(PropertyId::AnimationTimeline,
                                                                                u8"scroll()"))
            == "scroll()");

      auto view = ConvertFirstItem<css::computed::SingleAnimationTimeline>(PropertyId::AnimationTimeline,
                                                                           u8"view(x 10px auto)");
      REQUIRE(view.TryViewFunction());
      CHECK(view.TryViewFunction()->Parameters.Axis == ScrollAxis::X);
      CHECK(view.TryViewFunction()->Parameters.Insets.End().IsAuto());
      CHECK(Serialised(view) == "view(x 10px auto)");
      CHECK(Serialised(ConvertFirstItem<css::computed::SingleAnimationTimeline>(PropertyId::AnimationTimeline,
                                                                                u8"view(20%)"))
            == "view(20%)");
    }
  }

  TEST_CASE("Style Animation", "[Style][Values][Animations]")
  {
    css::computed::Animation animation;
    CHECK(animation.IsInitial());
    CHECK(animation.GetName().IsNone());
    CHECK(animation.GetIterationCount().IsNumber());
    CHECK(animation.GetDuration().IsAuto());
    CHECK(animation.GetTimingFunction() == css::computed::Animation::InitialTimingFunction());
    CHECK(animation.IsNameUnset());

    css::computed::Animation named {
      css::computed::SingleAnimationName {ScopedName {CSSOMStringAtom {u8"spin"}}}};
    CHECK_FALSE(named.IsInitial());
    CHECK(named.IsNameSet());

    named.SetDirection(css::computed::AnimationDirection::Alternate);
    named.FillPlayState(css::computed::AnimationPlayState::Paused);
    CHECK(named.GetDirection() == css::computed::AnimationDirection::Alternate);
    CHECK(named.IsPlayStateFilled());

    named.SetRange(css::computed::SingleAnimationRange {css::keywords::Cover {}, css::keywords::Contain {}});
    CHECK(named.IsRangeSet());
    CHECK(named.GetRange().End.GetName() == css::computed::SingleAnimationRangeName::Contain);
    named.ClearRange();
    CHECK(named.IsRangeUnset());
    CHECK(named.GetRangeStart().IsNormal());

    auto clone = css::computed::Animation::Clone(named);
    CHECK(clone == named);
    CHECK(clone.SortingIdentity() != named.SortingIdentity());
    clone.SetDelay(css::computed::SingleAnimationDelay {1});
    CHECK_FALSE(clone == named);

    named.SetDefaultTimingFunctionForKeyframes(css::computed::EasingFunction {});
    CHECK(named.DefaultTimingFunctionForKeyframes());

    css::computed::Animations list {css::computed::Animation {}};
    CHECK(list.ComputedLength() == 1);
    CHECK(list.IsInitial());
  }
}
