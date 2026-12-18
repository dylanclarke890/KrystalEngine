#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryFallbacks.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionVisibility.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Shadow/Computed/ScopedName.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  namespace
  {
    /// @brief Recreates the fixture's builder state as if building the style for a fallback with `tactics`.
    void UseFallback(BuilderFixture &fixture, List<css::computed::PositionTryFallbackTactic> tactics) noexcept
    {
      fixture.PositionTryFallback = ComputedStyleBuilderPositionTryFallback {nullptr, krys::move(tactics)};
      fixture.ResetContext();
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style anchor names", "[Style][Values][AnchorPosition]")
  {
    Build(PropertyId::AnchorName, u8"none");
    CHECK(Style.AnchorNames().IsNone());
    CHECK(Serialised(Style.AnchorNames()) == "none");
    Build(PropertyId::AnchorName, u8"--a, --b");
    CHECK(Serialised(Style.AnchorNames()) == "--a, --b");

    Build(PropertyId::PositionAnchor, u8"auto");
    CHECK(Style.PositionAnchor().IsAuto());
    Build(PropertyId::PositionAnchor, u8"--a");
    auto anchor = Style.PositionAnchor();
    CHECK(anchor.IsName());
    CHECK(Serialised(anchor) == "--a");

    CHECK(Convert<css::computed::PositionVisibility, PropertyId::PositionVisibility>(u8"always").IsAlways());
    CHECK(Serialised(Convert<css::computed::PositionVisibility, PropertyId::PositionVisibility>(
            u8"anchors-visible no-overflow"))
          == "anchors-visible no-overflow");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style PositionArea", "[Style][Values][AnchorPosition]")
  {
    CHECK(Convert<css::computed::PositionArea, PropertyId::PositionArea>(u8"none").IsNone());

    auto area = Convert<css::computed::PositionArea, PropertyId::PositionArea>(u8"top left");
    REQUIRE(area.IsValue());
    CHECK(area.TryValue().value().BlockOrXAxis().Track() == css::computed::PositionAreaTrack::Start);
    // The computed value puts the x axis first.
    CHECK(Serialised(area) == "left top");

    CHECK(Serialised(Convert<css::computed::PositionArea, PropertyId::PositionArea>(u8"span-all center"))
          == "span-all center");
    CHECK(Serialised(Convert<css::computed::PositionArea, PropertyId::PositionArea>(u8"start")) == "start");

    auto computed = [&](utf8_stringview css)
    {
      return Serialised(Convert<css::computed::PositionArea, PropertyId::PositionArea>(css));
    };
    // Logical axes are given by the keywords' order.
    CHECK(computed(u8"inline-end block-start") == "start end");
    CHECK(computed(u8"center span-self-inline-start") == "center span-self-start");
    CHECK(computed(u8"block-start center") == "start center");
    // span-all beside a keyword explicit about its axis is left out, and a keyword alone is that keyword.
    CHECK(computed(u8"block-start span-all") == "block-start");
    CHECK(computed(u8"top") == "top");
    CHECK(computed(u8"self-y-end") == "self-y-end");
    // Physical keywords keep their axis.
    CHECK(computed(u8"top left") == "left top");
    CHECK(computed(u8"center left") == "left center");
    CHECK(computed(u8"center") == "center");
  }

  TEST_CASE_METHOD(BuilderFixture, "Used position-area", "[Style][Values][AnchorPosition]")
  {
    using css::computed::PositionAreaTrack;
    using css::used::SelfPosition;
    auto ltr = WritingMode {};
    auto rtl = WritingMode {StyleWritingMode::HorizontalTb, text::TextDirection::RTL, TextOrientation::Mixed};
    auto used = [&](utf8_stringview css, WritingMode writingMode)
    {
      auto area = Convert<css::computed::PositionArea, PropertyId::PositionArea>(css);
      return css::ToUsed<css::used::PositionArea>(*area.TryValue(),
                                                  css::used::PositionAreaContext {writingMode, writingMode});
    };

    // Physical keywords are tracks in the container's coordinates, and normal aligns towards the anchor.
    CHECK(used(u8"left top", ltr)
          == css::used::PositionArea {PositionAreaTrack::Start, PositionAreaTrack::Start, SelfPosition::End,
                                      SelfPosition::End});
    // In right to left, the alignment towards the anchor is the inline start.
    CHECK(used(u8"left top", rtl)
          == css::used::PositionArea {PositionAreaTrack::Start, PositionAreaTrack::Start, SelfPosition::Start,
                                      SelfPosition::End});
    // Logical keywords follow the container's writing mode.
    CHECK(used(u8"inline-start block-end", rtl)
          == css::used::PositionArea {PositionAreaTrack::End, PositionAreaTrack::End, SelfPosition::End,
                                      SelfPosition::Start});
    CHECK(used(u8"center", ltr)
          == css::used::PositionArea {PositionAreaTrack::Center, PositionAreaTrack::Center,
                                      SelfPosition::Center, SelfPosition::Center});
    CHECK(used(u8"span-all", ltr)
          == css::used::PositionArea {PositionAreaTrack::SpanAll, PositionAreaTrack::SpanAll,
                                      SelfPosition::AnchorCenter, SelfPosition::AnchorCenter});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style PositionTryOrder", "[Style][Values][AnchorPosition]")
  {
    Build(PropertyId::PositionTryOrder, u8"most-inline-size");
    CHECK(Style.PositionTryOrder() == css::computed::PositionTryOrder::MostInlineSize);
    Build(PropertyId::PositionTryOrder, u8"normal");
    CHECK(Style.PositionTryOrder() == css::computed::PositionTryOrder::Normal);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style PositionTryFallbacks", "[Style][Values][AnchorPosition]")
  {
    Build(PropertyId::PositionTryFallbacks, u8"none");
    CHECK(Style.PositionTryFallbacks().IsNone());

    Build(PropertyId::PositionTryFallbacks, u8"--foo flip-block, flip-x flip-y, left");
    auto fallbacks = Style.PositionTryFallbacks();
    CHECK(Serialised(fallbacks) == "--foo flip-block, flip-x flip-y, left");

    REQUIRE(fallbacks.size() == 3);
    const auto &rule = fallbacks[0];
    REQUIRE(rule.IsRuleAndTactics());
    CHECK(rule.RuleAndTacticsFallback.Rule);
    REQUIRE(rule.RuleAndTacticsFallback.Tactics);
    CHECK(rule.RuleAndTacticsFallback.Tactics->front()
          == css::computed::PositionTryFallbackTactic::FlipBlock);

    CHECK_FALSE(fallbacks[1].RuleAndTacticsFallback.Rule);
    CHECK(fallbacks[2].IsPositionArea());
    CHECK((fallbacks[2] == fallbacks[2]));
    CHECK_FALSE((fallbacks[0] == fallbacks[2]));
  }

  TEST_CASE_METHOD(BuilderFixture, "Style self-alignment under position-try fallbacks",
                   "[Style][Values][AnchorPosition]")
  {
    auto alignSelf = [&](utf8_stringview value)
    {
      Build(PropertyId::AlignSelf, value);
      return Serialised(Style.AlignSelf());
    };
    auto justifySelf = [&](utf8_stringview value)
    {
      Build(PropertyId::JustifySelf, value);
      return Serialised(Style.JustifySelf());
    };

    CHECK(alignSelf(u8"start") == "start");

    UseFallback(*this, {css::computed::PositionTryFallbackTactic::FlipBlock});
    CHECK(alignSelf(u8"start") == "end");
    CHECK(alignSelf(u8"safe self-end") == "safe self-start");
    CHECK(alignSelf(u8"center") == "center");
    // `flip-block` leaves the inline axis alone.
    CHECK(justifySelf(u8"left") == "left");

    // In a horizontal writing mode, `flip-x` flips the inline axis.
    UseFallback(*this, {css::computed::PositionTryFallbackTactic::FlipX});
    CHECK(justifySelf(u8"left") == "right");
    CHECK(alignSelf(u8"start") == "start");

    // `flip-start` swaps the axes: `justify-self` applies to `align-self`, its physical positions resolved to
    // logical ones first.
    UseFallback(*this, {css::computed::PositionTryFallbackTactic::FlipStart});
    Build(PropertyId::JustifySelf, u8"left");
    CHECK(Serialised(Style.AlignSelf()) == "self-start");
    CHECK(Serialised(Style.JustifySelf()) == "right");
  }

  TEST_CASE("Position try order axes", "[Rendering][Style]")
  {
    WritingMode horizontal {StyleWritingMode::HorizontalTb, text::TextDirection::LTR, TextOrientation::Mixed};
    WritingMode vertical {StyleWritingMode::VerticalLr, text::TextDirection::LTR, TextOrientation::Mixed};

    using css::computed::PositionTryOrder;
    CHECK(css::BoxAxisForPositionTryOrder(PositionTryOrder::MostWidth, horizontal) == LogicalBoxAxis::Inline);
    CHECK(css::BoxAxisForPositionTryOrder(PositionTryOrder::MostWidth, vertical) == LogicalBoxAxis::Block);
    CHECK(css::BoxAxisForPositionTryOrder(PositionTryOrder::MostHeight, horizontal) == LogicalBoxAxis::Block);
    CHECK(css::BoxAxisForPositionTryOrder(PositionTryOrder::MostBlockSize, vertical)
          == LogicalBoxAxis::Block);
    CHECK(css::BoxAxisForPositionTryOrder(PositionTryOrder::MostInlineSize, vertical)
          == LogicalBoxAxis::Inline);
  }

  TEST_CASE("Position visibility named by keywords", "[Style][Values][AnchorPosition]")
  {
    computed::PositionVisibility visibility {keywords::AnchorsValid {}, keywords::NoOverflow {}};
    CHECK(visibility
          == computed::PositionVisibility {computed::PositionVisibilityValue::AnchorsValid,
                                           computed::PositionVisibilityValue::NoOverflow});
    CHECK(computed::PositionVisibility {keywords::Always {}}.IsAlways());
  }
}
