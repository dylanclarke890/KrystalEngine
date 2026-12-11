#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/WritingModes/Computed/UnicodeBidi.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("UnicodeBidi", "[Style][Values][WritingModes]")
  {
    CHECK(IsIsolated(computed::UnicodeBidi::Plaintext));
    CHECK(IsIsolated(computed::UnicodeBidi::IsolateOverride));
    CHECK_FALSE(IsIsolated(computed::UnicodeBidi::Embed));
    CHECK(IsOverride(computed::UnicodeBidi::Override));
    CHECK_FALSE(IsOverride(computed::UnicodeBidi::Isolate));
  }
}
