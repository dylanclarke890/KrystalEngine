#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Animation/AnimationTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/Animation/KeyframeAnimationOptions.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/WebAnimation.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/CSS/TypedOM/CSSUnitValue.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief A 100px tall scroller (`#scroller`) with `#subject`, 50px tall, 200px down its 450px of
    /// content. The subject's cover range is from 100px to 250px of scroll.
    constexpr const char8_t *SubjectMarkup =
      u8"<!DOCTYPE html><style>body{margin:0}#scroller{overflow:scroll;width:100px;height:100px;"
      u8"scrollbar-width:none}.spacer{height:200px}#subject{height:50px}</style>"
      u8"<div id=scroller><div class=spacer></div><div id=subject></div><div class=spacer></div></div>";

    KRYS_NODISCARD double Px(const CSSNumericValue &value) noexcept
    {
      const auto *unitValue = DynamicDowncast<CSSUnitValue>(value);
      REQUIRE(unitValue);
      CHECK(unitValue->UnitEnum() == css::UnitType::px);
      return unitValue->Value();
    }

    KRYS_NODISCARD Ref<ViewTimeline> CreateTimeline(AnimationPageFixture &fixture,
                                                    ViewTimelineInsetValue &&inset = DOMString(u8"auto"))
    {
      auto result = ViewTimeline::Create(
        *fixture.Document, {.Subject = ShareRefPtr(&fixture.ById(u8"subject")), .Inset = krys::move(inset)});
      REQUIRE(result.HasValue());
      return result.ReleaseValue();
    }
  }

  TEST_CASE("ViewTimeline: progress through the cover range", "[Animation][ViewTimeline]")
  {
    AnimationPageFixture fixture {SubjectMarkup};
    auto timeline = CreateTimeline(fixture);

    CHECK(timeline->Subject() == &fixture.ById(u8"subject"));
    CHECK(timeline->Source().get() == &fixture.ById(u8"scroller"));
    CHECK(Px(*timeline->StartOffset()) == 100);
    CHECK(Px(*timeline->EndOffset()) == 250);

    // Before the subject enters the scrollport, the progress is negative.
    CHECK(Percentage(timeline->CurrentTime()) == Catch::Approx(-100.0 / 1.5));
    ScrollTo(fixture, 175);
    CHECK(Percentage(timeline->CurrentTime()) == Catch::Approx(50));
    ScrollTo(fixture, 250);
    CHECK(Percentage(timeline->CurrentTime()) == Catch::Approx(100));

    timeline->DetachFromDocument();
  }

  TEST_CASE("ViewTimeline: named timeline ranges", "[Animation][ViewTimeline]")
  {
    AnimationPageFixture fixture {SubjectMarkup};
    auto timeline = CreateTimeline(fixture);

    auto checkInterval = [&](css::computed::SingleAnimationRangeName name, double start, double end)
    {
      auto [rangeStart, rangeEnd] = timeline->OffsetIntervalForTimelineRangeName(name);
      CHECK(rangeStart == Catch::Approx(start));
      CHECK(rangeEnd == Catch::Approx(end));
    };
    checkInterval(css::computed::SingleAnimationRangeName::Cover, 0, 1);
    checkInterval(css::computed::SingleAnimationRangeName::Contain, 1.0 / 3, 2.0 / 3);
    checkInterval(css::computed::SingleAnimationRangeName::Entry, 0, 1.0 / 3);
    checkInterval(css::computed::SingleAnimationRangeName::Exit, 2.0 / 3, 1);
    checkInterval(css::computed::SingleAnimationRangeName::EntryCrossing, 0, 1.0 / 3);
    checkInterval(css::computed::SingleAnimationRangeName::ExitCrossing, 2.0 / 3, 1);

    // The default attachment range is the cover range.
    auto [defaultStart, defaultEnd] = timeline->IntervalForAttachmentRange(
      {.Start = {css::keywords::Normal {}}, .End = {css::keywords::Normal {}}});
    CHECK(Percentage(defaultStart) == Catch::Approx(0));
    CHECK(Percentage(defaultEnd) == Catch::Approx(100));

    timeline->DetachFromDocument();
  }

  TEST_CASE("ViewTimeline: insets", "[Animation][ViewTimeline]")
  {
    AnimationPageFixture fixture {SubjectMarkup};

    SECTION("as text")
    {
      auto timeline = CreateTimeline(fixture, u8"10px 20px");
      CHECK(Px(*timeline->StartOffset()) == 120);
      CHECK(Px(*timeline->EndOffset()) == 240);
      timeline->DetachFromDocument();
    }

    SECTION("as a list")
    {
      auto timeline = CreateTimeline(fixture, List<ViewTimelineIndividualInset> {RefPtr<CSSNumericValue> {
                                                CSSUnitValue::Create(10, css::UnitType::Percentage)}});
      CHECK(Px(*timeline->StartOffset()) == 110);
      CHECK(Px(*timeline->EndOffset()) == 240);
      timeline->DetachFromDocument();
    }

    SECTION("invalid insets throw a TypeError")
    {
      auto expectTypeError = [&](ViewTimelineInsetValue &&inset)
      {
        auto result =
          ViewTimeline::Create(*fixture.Document, {.Subject = ShareRefPtr(&fixture.ById(u8"subject")),
                                                   .Inset = krys::move(inset)});
        REQUIRE(result.HasException());
        CHECK(result.GetException().Code() == ExceptionCode::TypeError);
      };
      expectTypeError(DOMString());
      expectTypeError(u8"lemon");
      expectTypeError(List<ViewTimelineIndividualInset> {});
      expectTypeError(List<ViewTimelineIndividualInset> {DOMString(u8"auto"), u8"auto", DOMString(u8"auto")});
      expectTypeError(List<ViewTimelineIndividualInset> {DOMString(u8"none")});
    }
  }

  TEST_CASE("ViewTimeline: keyframes in named timeline ranges", "[Animation][ViewTimeline]")
  {
    AnimationPageFixture fixture {SubjectMarkup};
    auto timeline = CreateTimeline(fixture);

    InputKeyframe from;
    from.Offset = DOMString(u8"contain 0%");
    from.Properties = {{u8"opacity", u8"0"}};
    InputKeyframe to;
    to.Offset = DOMString(u8"contain 100%");
    to.Properties = {{u8"opacity", u8"1"}};
    KeyframeAnimationOptions options;
    options.Timeline = ShareRefPtr<AnimationTimeline>(timeline.get());
    auto result =
      fixture.ById(u8"subject").Animate(List<InputKeyframe> {krys::move(from), krys::move(to)}, options);
    REQUIRE(result.HasValue());
    auto animation = result.ReleaseValue();
    fixture.TestFrame->UpdateRendering();

    // The keyframes sit at the contain range's place in the cover range.
    auto keyframes = animation->GetKeyframeEffect()->GetKeyframes();
    REQUIRE(keyframes.size() == 2);
    CHECK(keyframes[0].ComputedOffset == Catch::Approx(1.0 / 3));
    CHECK(keyframes[1].ComputedOffset == Catch::Approx(2.0 / 3));

    // Halfway through the cover range is halfway through the contain range.
    ScrollTo(fixture, 175);
    CHECK(fixture.Opacity(u8"subject") == Catch::Approx(0.5f));

    SECTION("an attachment range in a named range")
    {
      // Over the entry range, the keyframes' range starts after it.
      animation->SetRangeStart(u8"entry");
      animation->SetRangeEnd(u8"entry");
      CHECK(animation->Range().Start.GetName() == css::computed::SingleAnimationRangeName::Entry);
      auto [start, end] = timeline->IntervalForAttachmentRange(animation->Range());
      CHECK(Percentage(start) == Catch::Approx(0));
      CHECK(Percentage(end) == Catch::Approx(100.0 / 3));
    }

    animation->Cancel(WebAnimation::Silently::Yes);
    timeline->DetachFromDocument();
  }

  TEST_CASE("ViewTimeline: the box layout gives the ranges the render tree does", "[Animation][ViewTimeline]")
  {
    constexpr auto Style =
      u8"<!DOCTYPE html><style>body{margin:0}#scroller{overflow:scroll;width:100px;height:100px;"
      u8"scrollbar-width:none;border:7px solid}.spacer{height:200px}#subject{height:50px}</style>";
    auto body = GENERATE(
      // Relative positions count, and transforms don't.
      u8"<div id=scroller><div class=spacer></div><div id=subject style='position:relative;top:10px;"
      u8"transform:translateY(30px)'></div><div class=spacer></div></div>",
      // An absolutely positioned one moves with its containing block's scroller.
      u8"<div id=scroller style='position:relative'><div class=spacer></div><div class=spacer></div>"
      u8"<div id=subject style='position:absolute;top:130px'></div></div>",
      u8"<div style='position:relative;height:900px'><div id=scroller><div class=spacer></div>"
      u8"<div id=subject style='position:absolute;top:330px'></div></div></div>",
      // In the page.
      u8"<div style='height:700px'></div><div id=subject></div><div style='height:900px'></div>",
      // Sticky, and in something sticky.
      u8"<div id=scroller><div class=spacer></div><div style='height:150px'><div id=subject "
      u8"style='position:sticky;top:0'></div></div><div class=spacer></div></div>",
      u8"<div id=scroller><div class=spacer></div><div style='height:150px'><div style='position:sticky;"
      u8"top:10px;margin-bottom:5px'><div style='height:8px'></div><div id=subject></div></div></div>"
      u8"<div class=spacer></div></div>",
      u8"<div id=scroller><div class=spacer></div><div style='height:150px;padding-top:80px'><div id=subject "
      u8"style='position:sticky;bottom:0'></div></div><div class=spacer></div></div>",
      // Sticky at both ends, and with nowhere to go.
      u8"<div id=scroller><div class=spacer></div><div style='height:250px;padding-top:80px'><div id=subject "
      u8"style='position:sticky;top:-20px;bottom:-30px'></div></div><div class=spacer></div></div>",
      u8"<div id=scroller><div class=spacer></div><div style='height:50px'><div id=subject "
      u8"style='position:sticky;top:0;bottom:0'></div></div><div class=spacer></div></div>",
      // Larger than the scrollport, with scroll padding, in columns' and tables' boxes.
      u8"<div id=scroller style='scroll-padding:10px 0 20%'><div class=spacer></div><div id=subject "
      u8"style='height:170px'></div><div class=spacer></div></div>",
      u8"<div id=scroller><div class=spacer></div><table style='border-spacing:3px'><tr><td><div id=subject "
      u8"style='width:20px'></div></td></tr></table><div class=spacer></div></div>",
      u8"<div id=scroller><div class=spacer></div><div style='display:flex;height:90px;align-items:end'>"
      u8"<div id=subject style='width:20px'></div></div><div class=spacer></div></div>",
      // An inline box, a transformed one's child, and a scroller in another.
      u8"<div id=scroller><div class=spacer></div>xx <span id=subject style='padding:0 3px'>yy</span><div "
      u8"class=spacer></div></div>",
      u8"<div id=scroller><div class=spacer></div><div style='transform:scale(2);height:80px'><div "
      u8"id=subject></div></div><div class=spacer></div></div>",
      u8"<div style='overflow:hidden;height:90px'><div class=spacer></div><div id=scroller><div "
      u8"class=spacer></div><div id=subject></div><div class=spacer></div></div></div>");
    INFO(reinterpret_cast<const char *>(body));
    AnimationPageFixture fixture {utf8_string(Style) + body};
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    auto measure = [&](bool usesBoxLayout)
    {
      settings.UsesBoxLayout = usesBoxLayout;
      auto timeline = CreateTimeline(fixture);
      List<double> values {Px(*timeline->StartOffset()), Px(*timeline->EndOffset()),
                           Percentage(timeline->CurrentTime())};
      for (auto name :
           {css::computed::SingleAnimationRangeName::Contain, css::computed::SingleAnimationRangeName::Entry,
            css::computed::SingleAnimationRangeName::Exit})
      {
        auto [start, end] = timeline->OffsetIntervalForTimelineRangeName(name);
        values.push_back(start);
        values.push_back(end);
      }
      auto source = timeline->Source();
      timeline->DetachFromDocument();
      return std::pair {values, source};
    };
    auto [expected, expectedSource] = measure(false);
    auto [actual, actualSource] = measure(true);
    CHECK(actualSource == expectedSource);
    REQUIRE(actual.size() == expected.size());
    for (size_t i = 0; i < actual.size(); ++i)
    {
      INFO(i);
      CHECK(actual[i] == Catch::Approx(expected[i]).margin(0.001));
    }
  }

  TEST_CASE("ViewTimeline: an inline subject is measured from its padding", "[Animation][ViewTimeline]")
  {
    // The render tree measures from the top of its text.
    AnimationPageFixture fixture {
      u8"<!DOCTYPE html><style>body{margin:0;font:16px/20px Ahem}#scroller{overflow:scroll;width:100px;"
      u8"height:100px;scrollbar-width:none}.spacer{height:200px}</style><div id=scroller><div class=spacer>"
      u8"</div><span id=subject style='padding:3px'>yy</span><div class=spacer></div></div>"};
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    auto timeline = CreateTimeline(fixture);
    auto rect = fixture.ById(u8"subject").GetBoundingClientRect();
    CHECK(Px(*timeline->StartOffset()) == rect->Y() - 100);
    CHECK(Px(*timeline->EndOffset()) == rect->Y() + rect->Height());
    timeline->DetachFromDocument();
  }
}
