#include "Krystal.Web/Text/WritingMode.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::tests
{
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
