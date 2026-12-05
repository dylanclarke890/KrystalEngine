#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/EasingFunction.hpp"
#include "Krystal.Web/Style/Values/Animations/Animations.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/ScrollAnimations/ProgressTimelineAxes.hpp"
#include "Krystal.Web/Style/Values/ScrollAnimations/ProgressTimelineName.hpp"
#include "Krystal.Web/Style/Values/ScrollAnimations/ViewTimelineInsets.hpp"
#include "Krystal.Web/Style/Values/Transitions/Transitions.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style EasingFunction", "[Style][Values][Animations]")
  {
    auto easeIn = Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"ease-in");
    CHECK(easeIn.Value == TimingFunction {CubicBezierTimingFunction::EaseIn()});
    CHECK(easeIn.Keyword == css::computed::CubicBezierKeyword::EaseIn);
    CHECK(Serialised(easeIn) == "ease-in");
    CHECK(Created(easeIn) == "ease-in");

    auto custom = Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                         u8"cubic-bezier(0.1, 0.2, 0.3, 2)");
    REQUIRE(custom.Value.TryGet<CubicBezierTimingFunction>());
    CHECK(*custom.Value.TryGet<CubicBezierTimingFunction>() == CubicBezierTimingFunction {0.1, 0.2, 0.3, 2});
    CHECK_FALSE(custom.Keyword);
    // A keyword's curve written out serialises as the curve, not the keyword.
    auto easeCurve = Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                            u8"cubic-bezier(0.25, 0.1, 0.25, 1)");
    CHECK(Serialised(easeCurve) == "cubic-bezier(0.25, 0.1, 0.25, 1)");
    CHECK(easeCurve != css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::Ease));
    CHECK(Serialised(custom) == "cubic-bezier(0.1, 0.2, 0.3, 2)");

    auto steps =
      Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"steps(3, jump-start)");
    CHECK(steps.Value == TimingFunction {StepsTimingFunction {3, StepPosition::JumpStart}});
    CHECK(Serialised(steps) == "steps(3, jump-start)");
    CHECK(Serialised(
            Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"steps(2, end)"))
          == "steps(2)");
    auto stepStart =
      Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"step-start");
    CHECK(stepStart.Value == TimingFunction {StepsTimingFunction {1, StepPosition::Start}});

    // Points without an input are spread evenly between their neighbours.
    auto linear = Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                         u8"linear(0, 0.25, 1 75%, 1)");
    REQUIRE(linear.Value.TryGet<LinearTimingFunction>());
    const auto &points = linear.Value.TryGet<LinearTimingFunction>()->Points;
    REQUIRE(points.size() == 4);
    CHECK(points[1].Progress == 0.375);
    CHECK(points[2].Progress == 0.75);
    CHECK(points[3].Progress == 1);
    CHECK(Serialised(linear) == "linear(0 0%, 0.25 37.5%, 1 75%, 1 100%)");
    CHECK(Serialised(Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"linear"))
          == "linear");

    auto spring =
      Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"spring(1 100 10 0)");
    CHECK(spring.Value == TimingFunction {SpringTimingFunction {1, 100, 10, 0}});
    CHECK(Serialised(spring) == "spring(1 100 10 0)");

    CHECK(easeIn == Convert<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"ease-in"));
    CHECK_FALSE(easeIn == custom);

    auto deprecated =
      CreateTimingFunctionDeprecated(*Parse(PropertyId::AnimationTimingFunction, u8"steps(4)"));
    REQUIRE(deprecated);
    CHECK(*deprecated == TimingFunction {StepsTimingFunction {4, StepPosition::End}});
    CHECK_FALSE(CreateTimingFunctionDeprecated(*Parse(PropertyId::AnimationName, u8"spin")));
  }

  TEST_CASE("Style easing CSS text", "[Style][Values][Animations]")
  {
    auto text = [](const TimingFunction &function)
    {
      auto cssText = CssText(function);
      return std::string {cssText.begin(), cssText.end()};
    };
    CHECK(text({}) == "linear");
    CHECK(text(LinearTimingFunction {{{0, 0}, {1, 0.5}, {1, 1}}}) == "linear(0 0%, 1 50%, 1 100%)");
    // A curve with a keyword's control points is that keyword, however it was given.
    CHECK(text(CubicBezierTimingFunction::Ease()) == "ease");
    CHECK(text(CubicBezierTimingFunction::EaseIn()) == "ease-in");
    CHECK(text(CubicBezierTimingFunction::EaseOut()) == "ease-out");
    CHECK(text(CubicBezierTimingFunction::EaseInOut()) == "ease-in-out");
    CHECK(text(CubicBezierTimingFunction {0.1, 0.2, 0.3, 0.4}) == "cubic-bezier(0.1, 0.2, 0.3, 0.4)");
    // Jumping at the end is the default, so it's left out.
    CHECK(text(StepsTimingFunction {3, StepPosition::End}) == "steps(3)");
    CHECK(text(StepsTimingFunction {3, StepPosition::JumpEnd}) == "steps(3)");
    CHECK(text(StepsTimingFunction {3, StepPosition::JumpStart}) == "steps(3, jump-start)");
    CHECK(text(StepsTimingFunction {3, StepPosition::Start}) == "steps(3, start)");
    CHECK(text(SpringTimingFunction {1, 100, 10, 0}) == "spring(1 100 10 0)");
  }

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

    auto duration = Convert<SingleAnimationDuration>(PropertyId::AnimationDuration, u8"2s");
    CHECK(duration.TryTime().value().Value == 2);
    CHECK(Convert<SingleAnimationDuration>(PropertyId::AnimationDuration, u8"auto").IsAuto());
    CHECK(
      Convert<SingleAnimationIterationCount>(PropertyId::AnimationIterationCount, u8"infinite").IsInfinite());
    CHECK(Serialised(Convert<SingleAnimationIterationCount>(PropertyId::AnimationIterationCount, u8"2.5"))
          == "2.5");

    SECTION("timeline")
    {
      CHECK(Convert<SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"auto").IsAuto());
      CHECK(Convert<SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"none").IsNone());
      auto named = Convert<SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"--scroller");
      CHECK(named.TryCustomIdentifier().value().Value == u8"--scroller");

      auto scroll = Convert<SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"scroll(root inline)");
      REQUIRE(scroll.TryScrollFunction());
      CHECK(scroll.TryScrollFunction()->Parameters.Scroller == Scroller::Root);
      CHECK(scroll.TryScrollFunction()->Parameters.Axis == ScrollAxis::Inline);
      CHECK(Serialised(scroll) == "scroll(root inline)");
      CHECK(Created(scroll) == "scroll(root inline)");
      CHECK(Serialised(Convert<SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"scroll()"))
            == "scroll()");

      auto view = Convert<SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"view(x 10px auto)");
      REQUIRE(view.TryViewFunction());
      CHECK(view.TryViewFunction()->Parameters.Axis == ScrollAxis::X);
      CHECK(view.TryViewFunction()->Parameters.Insets.End().IsAuto());
      CHECK(Serialised(view) == "view(x 10px auto)");
      CHECK(Serialised(Convert<SingleAnimationTimeline>(PropertyId::AnimationTimeline, u8"view(20%)"))
            == "view(20%)");
    }

    SECTION("range")
    {
      auto cover = Convert<SingleAnimationRangeStart>(PropertyId::AnimationRangeStart, u8"cover 10%");
      CHECK(cover.GetName() == SingleAnimationRangeName::Cover);
      CHECK(Serialised(cover) == "cover 10%");
      // The default offset (0% for a start, 100% for an end) is omitted.
      CHECK(Serialised(Convert<SingleAnimationRangeStart>(PropertyId::AnimationRangeStart, u8"entry 0%"))
            == "entry");
      CHECK(Serialised(Convert<SingleAnimationRangeEnd>(PropertyId::AnimationRangeEnd, u8"exit 100%"))
            == "exit");
      CHECK(Serialised(Convert<SingleAnimationRangeEnd>(PropertyId::AnimationRangeEnd, u8"exit 0%"))
            == "exit 0%");
      CHECK(Serialised(Convert<SingleAnimationRangeStart>(PropertyId::AnimationRangeStart, u8"20px"))
            == "20px");
      CHECK(Convert<SingleAnimationRangeEnd>(PropertyId::AnimationRangeEnd, u8"normal").IsNormal());

      auto viewDefault = SingleAnimationRange::DefaultForViewTimeline();
      CHECK(viewDefault.Start.GetName() == SingleAnimationRangeName::Cover);
      CHECK(viewDefault.End.HasDefaultOffset());
      CHECK(SingleAnimationRange {css::keywords::Normal {}, css::keywords::Normal {}}.IsDefault());

      CHECK(ConvertSingleAnimationRangeNameToValueId(SingleAnimationRangeName::EntryCrossing)
            == css::ValueId::EntryCrossing);
      CHECK(ConvertValueIdToSingleAnimationRangeName(css::ValueId::Exit) == SingleAnimationRangeName::Exit);
      CHECK(ConvertRangeStringToSingleTimelineRangeName(u8"contain") == SingleAnimationRangeName::Contain);
      CHECK(ConvertSingleAnimationRangeNameToRangeString(SingleAnimationRangeName::ExitCrossing)
            == u8"exit-crossing");

      auto deprecated = DeprecatedConvertCSSValueToStyle<SingleAnimationRangeStart>(
        nullptr, *Parse(PropertyId::AnimationRangeStart, u8"contain 25%"));
      REQUIRE(deprecated);
      CHECK(deprecated->GetName() == SingleAnimationRangeName::Contain);
    }
  }

  TEST_CASE("Style Animation", "[Style][Values][Animations]")
  {
    Animation animation;
    CHECK(animation.IsInitial());
    CHECK(animation.GetName().IsNone());
    CHECK(animation.GetIterationCount().IsNumber());
    CHECK(animation.GetDuration().IsAuto());
    CHECK(animation.GetTimingFunction() == Animation::InitialTimingFunction());
    CHECK(animation.IsNameUnset());

    Animation named {SingleAnimationName {ScopedName {CSSOMStringAtom {u8"spin"}}}};
    CHECK_FALSE(named.IsInitial());
    CHECK(named.IsNameSet());

    named.SetDirection(AnimationDirection::Alternate);
    named.FillPlayState(AnimationPlayState::Paused);
    CHECK(named.GetDirection() == AnimationDirection::Alternate);
    CHECK(named.IsPlayStateFilled());

    named.SetRange(SingleAnimationRange {css::keywords::Cover {}, css::keywords::Contain {}});
    CHECK(named.IsRangeSet());
    CHECK(named.GetRange().End.GetName() == SingleAnimationRangeName::Contain);
    named.ClearRange();
    CHECK(named.IsRangeUnset());
    CHECK(named.GetRangeStart().IsNormal());

    auto clone = Animation::Clone(named);
    CHECK(clone == named);
    CHECK(clone.SortingIdentity() != named.SortingIdentity());
    clone.SetDelay(SingleAnimationDelay {1});
    CHECK_FALSE(clone == named);

    named.SetDefaultTimingFunctionForKeyframes(css::computed::EasingFunction {});
    CHECK(named.DefaultTimingFunctionForKeyframes());

    Animations list {Animation {}};
    CHECK(list.ComputedLength() == 1);
    CHECK(list.IsInitial());
  }

  TEST_CASE_METHOD(BuilderFixture, "Style Transition", "[Style][Values][Transitions]")
  {
    CHECK(Convert<SingleTransitionProperty>(PropertyId::TransitionProperty, u8"all").IsAll());
    CHECK(Convert<SingleTransitionProperty>(PropertyId::TransitionProperty, u8"none").IsNone());

    auto opacity = Convert<SingleTransitionProperty>(PropertyId::TransitionProperty, u8"opacity");
    CHECK(opacity.IsSingleProperty());
    CHECK(Serialised(opacity) == "opacity");
    auto custom = Convert<SingleTransitionProperty>(PropertyId::TransitionProperty, u8"--my-prop");
    CHECK(custom.IsSingleProperty());
    CHECK(Serialised(custom) == "--my-prop");
    auto unknown = Convert<SingleTransitionProperty>(PropertyId::TransitionProperty, u8"not-a-property");
    CHECK(unknown.IsUnknownProperty());
    CHECK(Serialised(unknown) == "not-a-property");

    Transition transition;
    CHECK(transition.IsInitial());
    CHECK(transition.GetBehavior() == TransitionBehavior::Normal);
    Transition width {SingleTransitionProperty {PropertyId::Width}};
    CHECK_FALSE(width.IsInitial());
    width.SetDuration(SingleTransitionDuration {0.5});
    width.SetBehavior(TransitionBehavior::AllowDiscrete);
    CHECK(width.IsDurationSet());
    CHECK(width.GetBehavior() == TransitionBehavior::AllowDiscrete);
    auto clone = Transition::Clone(width);
    CHECK(clone == width);
    clone.ClearDuration();
    CHECK(clone.IsDurationUnset());
    CHECK_FALSE(clone == width);

    Transitions list {Transition {}};
    CHECK(list.ComputedLength() == 1);
    CHECK(list.IsInitial());
  }

  TEST_CASE_METHOD(BuilderFixture, "Style scroll timelines", "[Style][Values][ScrollAnimations]")
  {
    auto name = Convert<ProgressTimelineName>(PropertyId::ScrollTimelineName, u8"--a");
    CHECK(name.Value.Value == u8"--a");
    CHECK(Serialised(name) == "--a");

    auto single = Convert<ViewTimelineInsets>(PropertyId::ViewTimelineInset, u8"10px 20%");
    const auto &inset = *single.begin();
    CHECK(inset.Start() != inset.End());
    CHECK(Serialised(single) == "10px 20%");
    // The pair serialises minimally.
    CHECK(Serialised(Convert<ViewTimelineInsets>(PropertyId::ViewTimelineInset, u8"auto auto")) == "auto");

    auto insets = Convert<ViewTimelineInsets>(PropertyId::ViewTimelineInset, u8"auto, 5px 10px");
    CHECK(Serialised(insets) == "auto, 5px 10px");
    CHECK(Serialised(ViewTimelineInsets {css::keywords::Auto {}}) == "auto");
    CHECK(Serialised(ProgressTimelineAxes {css::keywords::Block {}}) == "block");
  }
}
