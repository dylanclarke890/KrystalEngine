#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::tests
{
  TEST_CASE("RenderStyleConstants", "[Rendering][Style][RenderStyleConstants]")
  {
    SECTION("Parent pseudo-elements")
    {
      CHECK(ParentPseudoElement(PseudoElementType::FirstLetter) == PseudoElementType::FirstLine);
      CHECK_FALSE(ParentPseudoElement(PseudoElementType::Before));
      CHECK(AllPseudoElementTypes.contains(PseudoElementType::Marker));
    }

    SECTION("Clip boxes")
    {
      CHECK(ClipMax(css::computed::FillBox::ContentBox, css::computed::FillBox::PaddingBox)
            == css::computed::FillBox::PaddingBox);
      CHECK(ClipMax(css::computed::FillBox::BorderBox, css::computed::FillBox::ContentBox)
            == css::computed::FillBox::BorderBox);
      CHECK(ClipMax(css::computed::FillBox::Text, css::computed::FillBox::ContentBox)
            == css::computed::FillBox::ContentBox);
      CHECK(ClipMax(css::computed::FillBox::Text, css::computed::FillBox::NoClip)
            == css::computed::FillBox::NoClip);
    }

    SECTION("Page breaks")
    {
      CHECK(AlwaysPageBreak(css::computed::BreakBetween::Page));
      CHECK(AlwaysPageBreak(css::computed::BreakBetween::VersoPage));
      CHECK_FALSE(AlwaysPageBreak(css::computed::BreakBetween::Column));
      CHECK_FALSE(AlwaysPageBreak(css::computed::BreakBetween::Auto));
    }

    SECTION("Transform boxes")
    {
      CHECK(TransformBoxToCSSBoxType(css::computed::TransformBox::FillBox) == CSSBoxType::FillBox);
      CHECK(TransformBoxToCSSBoxType(css::computed::TransformBox::ViewBox) == CSSBoxType::ViewBox);
      CHECK(TransformBoxToCSSBoxType(css::computed::TransformBox::ContentBox) == CSSBoxType::ContentBox);
    }
  }

  TEST_CASE("UnicodeBidi", "[Core][UnicodeBidi]")
  {
    CHECK(IsIsolated(css::computed::UnicodeBidi::Plaintext));
    CHECK(IsIsolated(css::computed::UnicodeBidi::IsolateOverride));
    CHECK_FALSE(IsIsolated(css::computed::UnicodeBidi::Embed));
    CHECK(IsOverride(css::computed::UnicodeBidi::Override));
    CHECK_FALSE(IsOverride(css::computed::UnicodeBidi::Isolate));
  }

  TEST_CASE("WritingMode: text orientation keeps the writing mode", "[Core][WritingMode]")
  {
    WritingMode mode {StyleWritingMode::VerticalLr, text::TextDirection::LTR, TextOrientation::Mixed};
    mode.SetTextOrientation(TextOrientation::Sideways);
    CHECK(mode.ComputedWritingMode() == StyleWritingMode::VerticalLr);
    CHECK(mode.ComputedTextOrientation() == TextOrientation::Sideways);
    mode.SetTextOrientation(TextOrientation::Upright);
    CHECK(mode.ComputedTextOrientation() == TextOrientation::Upright);
    CHECK(mode.ComputedWritingMode() == StyleWritingMode::VerticalLr);
  }
}
