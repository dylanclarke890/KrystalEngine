#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignContent.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignItems.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifyContent.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentDistribution.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentPosition.hpp"
#include "Krystal.Web/CSS/Align/Used/OverflowAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  namespace
  {
    template <typename T, PropertyId Property>
    std::string RoundTripAlignment(BuilderFixture &fixture, utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T, Property>(value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style alignment values", "[Style][Values][Align]")
  {
    SECTION("align-items and justify-items")
    {
      CHECK(Convert<css::computed::AlignItems, PropertyId::AlignItems>(u8"normal").IsNormal());
      CHECK(RoundTripAlignment<css::computed::AlignItems, PropertyId::AlignItems>(*this, u8"center")
            == "center");
      CHECK(RoundTripAlignment<css::computed::AlignItems, PropertyId::AlignItems>(*this, u8"last baseline")
            == "last baseline");
      CHECK(RoundTripAlignment<css::computed::AlignItems, PropertyId::AlignItems>(*this, u8"unsafe end")
            == "unsafe end");
      CHECK(RoundTripAlignment<css::computed::JustifyItems, PropertyId::JustifyItems>(*this, u8"legacy left")
            == "legacy left");
      CHECK(RoundTripAlignment<css::computed::JustifyItems, PropertyId::JustifyItems>(*this, u8"stretch")
            == "stretch");
    }

    SECTION("justify-items: legacy on its own computes from the parent's")
    {
      using css::computed::JustifyItems;
      constexpr JustifyItems bare = css::computed::InitialJustifyItems();
      constexpr JustifyItems right {css::keywords::Legacy {}, css::keywords::Right {}};
      constexpr JustifyItems center {css::keywords::Center {}};
      CHECK(bare.IsLegacyNone());
      CHECK(bare.ResolveLegacy(right) == right);
      CHECK(bare.ResolveLegacy(center).IsNormal());
      CHECK(bare.ResolveLegacy(bare).IsNormal());
      CHECK(center.ResolveLegacy(right) == center);
    }

    SECTION("align-self and justify-self")
    {
      CHECK(RoundTripAlignment<css::computed::AlignSelf, PropertyId::AlignSelf>(*this, u8"auto") == "auto");
      // flex-start computes to flow-start, whose legacy value alias it is.
      CHECK(RoundTripAlignment<css::computed::AlignSelf, PropertyId::AlignSelf>(*this, u8"safe flex-start")
            == "safe flow-start");
      CHECK(RoundTripAlignment<css::computed::AlignSelf, PropertyId::AlignSelf>(*this, u8"safe normal")
            == "safe normal");
      CHECK(RoundTripAlignment<css::computed::JustifySelf, PropertyId::JustifySelf>(*this, u8"self-end")
            == "self-end");
      CHECK(RoundTripAlignment<css::computed::JustifySelf, PropertyId::JustifySelf>(*this, u8"anchor-center")
            == "anchor-center");
    }

    SECTION("align-content and justify-content")
    {
      CHECK(
        RoundTripAlignment<css::computed::AlignContent, PropertyId::AlignContent>(*this, u8"space-between")
        == "space-between");
      CHECK(
        RoundTripAlignment<css::computed::AlignContent, PropertyId::AlignContent>(*this, u8"first baseline")
        == "baseline");
      CHECK(
        RoundTripAlignment<css::computed::JustifyContent, PropertyId::JustifyContent>(*this, u8"safe center")
        == "safe center");
      CHECK(RoundTripAlignment<css::computed::JustifyContent, PropertyId::JustifyContent>(*this, u8"normal")
            == "normal");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "align-self holds only its computed values", "[Style][Values][Align]")
  {
    using computed::AlignSelf;
    STATIC_REQUIRE(sizeof(AlignSelf) == 1uz);
    // An overflow position only goes with a position.
    STATIC_REQUIRE(ConstructibleFrom<AlignSelf, keywords::Center, keywords::Safe>);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<AlignSelf, keywords::Stretch, keywords::Safe>);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<AlignSelf, keywords::Baseline, keywords::Safe>);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<AlignSelf, keywords::Left>);

    auto safeFlexStart = Convert<AlignSelf, PropertyId::AlignSelf>(u8"safe flex-start");
    CHECK(safeFlexStart.Alternative() == AlignSelf::Kind::Positioned);
    CHECK(safeFlexStart.Positioned() == AlignSelf::Position::FlowStart);
    CHECK(safeFlexStart.Overflow() == computed::OverflowPosition::Safe);
    CHECK(safeFlexStart == AlignSelf {keywords::FlowStart {}, keywords::Safe {}});

    auto lastBaseline = Convert<AlignSelf, PropertyId::AlignSelf>(u8"last baseline");
    CHECK(lastBaseline.Baseline() == computed::BaselinePreference::Last);
    CHECK_FALSE(lastBaseline.Positioned().has_value());
    CHECK_FALSE(lastBaseline.Overflow().has_value());

    CHECK(Convert<AlignSelf, PropertyId::AlignSelf>(u8"auto").IsAuto());
    CHECK(Convert<AlignSelf, PropertyId::AlignSelf>(u8"normal").IsNormal());
    CHECK(Convert<AlignSelf, PropertyId::AlignSelf>(u8"stretch").IsStretch());
    CHECK(Convert<AlignSelf, PropertyId::AlignSelf>(u8"anchor-center").IsAnchorCenter());
    CHECK_FALSE(AlignSelf {keywords::Center {}}.Overflow().has_value());
    CHECK_FALSE(AlignSelf {keywords::Stretch {}}.Baseline().has_value());

    CHECK(RoundTripAlignment<AlignSelf, PropertyId::AlignSelf>(*this, u8"first baseline") == "baseline");
    CHECK(RoundTripAlignment<AlignSelf, PropertyId::AlignSelf>(*this, u8"unsafe self-end")
          == "unsafe self-end");
    CHECK(RoundTripAlignment<AlignSelf, PropertyId::AlignSelf>(*this, u8"flex-end") == "flow-end");
    CHECK(RoundTripAlignment<AlignSelf, PropertyId::AlignSelf>(*this, u8"anchor-center") == "anchor-center");
  }

  TEST_CASE_METHOD(BuilderFixture, "The other alignment properties hold only their computed values",
                   "[Style][Values][Align]")
  {
    STATIC_REQUIRE(sizeof(computed::AlignItems) == 1uz);
    STATIC_REQUIRE(sizeof(computed::AlignContent) == 1uz);
    STATIC_REQUIRE(sizeof(computed::JustifyItems) == 1uz);
    STATIC_REQUIRE(sizeof(computed::JustifyContent) == 1uz);
    STATIC_REQUIRE(sizeof(computed::JustifySelf) == 1uz);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<computed::AlignItems, keywords::Normal, keywords::Safe>);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<computed::AlignItems, keywords::Left>);
    STATIC_REQUIRE(ConstructibleFrom<computed::JustifyItems, keywords::Left, keywords::Safe>);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<computed::JustifyItems, keywords::Legacy, keywords::Start>);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<computed::JustifyContent, keywords::Baseline>);
    STATIC_REQUIRE_FALSE(ConstructibleFrom<computed::AlignContent, keywords::SpaceBetween, keywords::Safe>);

    auto justifySelf = Convert<computed::JustifySelf, PropertyId::JustifySelf>(u8"safe flex-end");
    CHECK(justifySelf.Positioned() == computed::JustifySelf::Position::FlowEnd);
    CHECK(justifySelf.Overflow() == computed::OverflowPosition::Safe);
    CHECK(Convert<computed::JustifySelf, PropertyId::JustifySelf>(u8"unsafe right")
          == computed::JustifySelf {keywords::Right {}, keywords::Unsafe {}});

    CHECK(Convert<computed::AlignItems, PropertyId::AlignItems>(u8"flex-start")
          == computed::AlignItems {keywords::FlowStart {}});
    CHECK(Convert<computed::AlignItems, PropertyId::AlignItems>(u8"last baseline").Baseline()
          == computed::BaselinePreference::Last);

    auto legacyRight = Convert<computed::JustifyItems, PropertyId::JustifyItems>(u8"right legacy");
    CHECK(legacyRight.Legacy() == computed::LegacyPosition::Right);
    CHECK_FALSE(legacyRight.IsLegacyNone());
    CHECK(computed::JustifyItems {keywords::Legacy {}}.IsLegacyNone());
    CHECK(Serialised(computed::JustifyItems {keywords::Legacy {}}) == "normal");
    CHECK(RoundTripAlignment<computed::JustifyItems, PropertyId::JustifyItems>(*this, u8"right legacy")
          == "legacy right");

    auto spaceAround = Convert<computed::AlignContent, PropertyId::AlignContent>(u8"space-around");
    CHECK(spaceAround.Distribution() == computed::ContentDistribution::SpaceAround);
    CHECK_FALSE(spaceAround.Positioned().has_value());
    CHECK(RoundTripAlignment<computed::AlignContent, PropertyId::AlignContent>(*this, u8"safe flex-end")
          == "safe flow-end");
    CHECK(RoundTripAlignment<computed::JustifyContent, PropertyId::JustifyContent>(*this, u8"stretch")
          == "stretch");
    CHECK(RoundTripAlignment<computed::JustifyContent, PropertyId::JustifyContent>(*this, u8"unsafe left")
          == "unsafe left");
  }

  TEST_CASE("Computed alignments are used as the formatting context says", "[Style][Values][Align]")
  {
    namespace computed = css::computed;
    namespace keywords = css::keywords;
    using css::used::OverflowAlignment;
    using css::used::SelfAlignment;
    using css::used::SelfPosition;

    auto rtl = WritingMode {StyleWritingMode::HorizontalTb, text::TextDirection::RTL, TextOrientation::Mixed};

    SECTION("self alignments")
    {
      SelfAlignment normal {SelfPosition::End};
      auto context = css::used::SelfAlignmentContext {LogicalBoxAxis::Inline, WritingMode {}, WritingMode {}};
      auto used = [&](const auto &value)
      {
        return css::ToUsed<SelfAlignment>(value, normal, context);
      };

      // `auto` behaves as the parent's `*-items`, or as `normal` without one.
      CHECK(css::ToUsed<SelfAlignment>(computed::AlignSelf {keywords::Auto {}},
                                       computed::AlignItems {keywords::Center {}}, normal, context)
            == SelfAlignment {SelfPosition::Center});
      CHECK(css::ToUsed<SelfAlignment>(computed::AlignSelf {keywords::Start {}},
                                       computed::AlignItems {keywords::Center {}}, normal, context)
            == SelfAlignment {SelfPosition::Start});
      CHECK(css::ToUsed<SelfAlignment>(computed::JustifySelf {keywords::Auto {}},
                                       computed::JustifyItems {keywords::Normal {}}, normal, context)
            == normal);
      CHECK(used(computed::AlignSelf {keywords::Auto {}}) == normal);

      CHECK(used(computed::AlignItems {keywords::Normal {}}) == normal);
      CHECK(used(computed::AlignItems {keywords::Stretch {}}) == SelfAlignment {SelfPosition::Stretch});
      CHECK(used(computed::AlignItems {keywords::Baseline {}}) == SelfAlignment {SelfPosition::Baseline});
      CHECK(used(computed::AlignItems {keywords::Baseline {}, keywords::Last {}})
            == SelfAlignment {SelfPosition::LastBaseline});
      CHECK(used(computed::AlignSelf {keywords::Normal {}, keywords::Safe {}})
            == SelfAlignment {normal.Position(), OverflowAlignment::Safe});
      CHECK(used(computed::JustifyItems {keywords::Legacy {}}) == normal);
      CHECK(used(computed::JustifyItems {keywords::Legacy {}, keywords::Center {}})
            == SelfAlignment {SelfPosition::Center});

      // Positions relative to something else are resolved to start or end in the context.
      CHECK(used(computed::JustifySelf {keywords::Right {}, keywords::Safe {}})
            == SelfAlignment {SelfPosition::End, OverflowAlignment::Safe});
      CHECK(used(computed::JustifySelf {keywords::Left {}}) == SelfAlignment {SelfPosition::Start});
      CHECK(used(computed::JustifySelf {keywords::FlexEnd {}}) == SelfAlignment {SelfPosition::End});
      CHECK(used(computed::JustifySelf {keywords::SelfStart {}}) == SelfAlignment {SelfPosition::Start});
      CHECK(used(computed::JustifyItems {keywords::Legacy {}, keywords::Right {}})
            == SelfAlignment {SelfPosition::End});

      context.ContainerWritingMode = rtl;
      CHECK(used(computed::JustifySelf {keywords::Left {}}) == SelfAlignment {SelfPosition::End});
      CHECK(used(computed::JustifySelf {keywords::SelfStart {}}) == SelfAlignment {SelfPosition::End});

      context.FlowReversed = true;
      CHECK(used(computed::AlignSelf {keywords::FlexStart {}}) == SelfAlignment {SelfPosition::End});
      CHECK(used(computed::AlignSelf {keywords::Start {}}) == SelfAlignment {SelfPosition::Start});
    }

    SECTION("content alignments")
    {
      css::used::ContentAlignment normal {css::used::ContentPosition::End};
      auto context = css::used::ContentAlignmentContext {LogicalBoxAxis::Inline, WritingMode {}};
      auto used = [&](const auto &value)
      {
        return css::ToUsed<css::used::ContentAlignment>(value, normal, context);
      };
      CHECK(used(computed::AlignContent {keywords::Normal {}}) == normal);
      CHECK(used(computed::AlignContent {keywords::Baseline {}, keywords::Last {}})
            == css::used::ContentAlignment {css::used::ContentPosition::LastBaseline});
      CHECK(used(computed::JustifyContent {keywords::SpaceEvenly {}})
            == css::used::ContentAlignment {css::used::ContentPosition::Normal,
                                            css::used::ContentDistribution::SpaceEvenly});
      CHECK(used(computed::JustifyContent {keywords::Left {}, keywords::Unsafe {}})
            == css::used::ContentAlignment {css::used::ContentPosition::Start,
                                            css::used::ContentDistribution::Default,
                                            OverflowAlignment::Unsafe});

      context.ContainerWritingMode = rtl;
      CHECK(used(computed::JustifyContent {keywords::Left {}}).Position() == css::used::ContentPosition::End);

      context.FlowReversed = true;
      CHECK(used(computed::JustifyContent {keywords::FlexStart {}}).Position()
            == css::used::ContentPosition::End);
    }
  }

  TEST_CASE("Computed alignments compare what goes with the keyword", "[Style][Values][Align]")
  {
    namespace computed = css::computed;
    namespace keywords = css::keywords;

    SECTION("what goes with the keyword is compared")
    {
      CHECK(computed::AlignSelf {keywords::Center {}}
            != computed::AlignSelf {keywords::Center {}, keywords::Safe {}});
      CHECK(computed::AlignSelf {keywords::Baseline {}}
            == computed::AlignSelf {keywords::Baseline {}, keywords::First {}});
      CHECK(computed::AlignSelf {keywords::Baseline {}}.IsFirstBaseline());
      CHECK_FALSE(computed::AlignSelf {keywords::Baseline {}, keywords::Last {}}.IsFirstBaseline());
    }
  }
}
