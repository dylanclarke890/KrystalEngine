#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Align/Computed/AlignContent.hpp"
#include "Krystal.Web/Css/Align/Computed/AlignItems.hpp"
#include "Krystal.Web/Css/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Computed/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Computed/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Computed/GapGutter.hpp"
#include "Krystal.Web/Css/Align/Computed/ItemPosition.hpp"
#include "Krystal.Web/Css/Align/Computed/JustifyContent.hpp"
#include "Krystal.Web/Css/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/Css/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Computed/OverflowAlignment.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeywordConversion.hpp"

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

    SECTION("align-self and justify-self")
    {
      CHECK(RoundTripAlignment<css::computed::AlignSelf, PropertyId::AlignSelf>(*this, u8"auto") == "auto");
      CHECK(RoundTripAlignment<css::computed::AlignSelf, PropertyId::AlignSelf>(*this, u8"safe flex-start")
            == "safe flex-start");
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

    SECTION("gaps")
    {
      CHECK(Convert<css::computed::GapGutter, PropertyId::ColumnGap>(u8"normal").IsNormal());
      CHECK(RoundTripAlignment<css::computed::GapGutter, PropertyId::RowGap>(*this, u8"12px") == "12px");
      CHECK(RoundTripAlignment<css::computed::GapGutter, PropertyId::RowGap>(*this, u8"10%") == "10%");
    }
  }

  TEST_CASE("Computed alignments resolve for layout", "[Style][Values][Align]")
  {
    namespace computed = css::computed;
    namespace keywords = css::keywords;

    SECTION("self and default alignments")
    {
      StyleSelfAlignmentData fallback {css::computed::ItemPosition::End};
      CHECK(computed::AlignSelf {keywords::Auto {}}.Resolve()
            == StyleSelfAlignmentData {css::computed::ItemPosition::Auto});
      CHECK(computed::AlignSelf {keywords::Auto {}}.Resolve(fallback) == fallback);
      CHECK(computed::AlignItems {keywords::Normal {}}.Resolve(fallback) == fallback);
      CHECK(computed::AlignItems {keywords::Stretch {}}.Resolve(fallback)
            == StyleSelfAlignmentData {css::computed::ItemPosition::Stretch});
      CHECK(computed::AlignItems {keywords::Baseline {}}.Resolve()
            == StyleSelfAlignmentData {css::computed::ItemPosition::Baseline});
      CHECK(computed::AlignItems {keywords::Baseline {}, keywords::Last {}}.Resolve()
            == StyleSelfAlignmentData {css::computed::ItemPosition::LastBaseline});
      CHECK(computed::JustifySelf {keywords::Right {}, keywords::Safe {}}.Resolve()
            == StyleSelfAlignmentData {css::computed::ItemPosition::Right,
                                       css::computed::OverflowAlignment::Safe});
      CHECK(computed::JustifyItems {keywords::Legacy {}}.Resolve(fallback) == fallback);
      CHECK(computed::JustifyItems {keywords::Legacy {}}.Resolve()
            == StyleSelfAlignmentData {css::computed::ItemPosition::Legacy});
      CHECK(computed::JustifyItems {keywords::Legacy {}, keywords::Center {}}.Resolve(fallback)
            == StyleSelfAlignmentData {css::computed::ItemPosition::Center,
                                       css::computed::OverflowAlignment::Default,
                                       css::computed::ItemPositionType::Legacy});
    }

    SECTION("content alignments")
    {
      StyleContentAlignmentData fallback {css::computed::ContentPosition::End};
      CHECK(computed::AlignContent {keywords::Normal {}}.Resolve(fallback) == fallback);
      CHECK(computed::AlignContent {keywords::Baseline {}, keywords::Last {}}.Resolve()
            == StyleContentAlignmentData {css::computed::ContentPosition::LastBaseline});
      CHECK(computed::JustifyContent {keywords::SpaceEvenly {}}.Resolve(fallback)
            == StyleContentAlignmentData {css::computed::ContentPosition::Normal,
                                          css::computed::ContentDistribution::SpaceEvenly});
      CHECK(computed::JustifyContent {keywords::Left {}, keywords::Unsafe {}}.Resolve()
            == StyleContentAlignmentData {css::computed::ContentPosition::Left,
                                          css::computed::ContentDistribution::Default,
                                          css::computed::OverflowAlignment::Unsafe});
    }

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
