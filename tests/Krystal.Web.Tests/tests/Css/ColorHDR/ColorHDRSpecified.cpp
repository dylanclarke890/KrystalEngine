#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimitMix.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("<'dynamic-range-limit'>: parsing", "[CSS][Properties][Consumers][Color]")
  {
    using specified::DynamicRangeLimit;

    CHECK(ParseToText<DynamicRangeLimit>(u8"standard") == "standard");
    CHECK(ParseToText<DynamicRangeLimit>(u8"no-limit") == "no-limit");
    CHECK(ParseToText<DynamicRangeLimit>(u8"constrained") == "constrained");
    CHECK(ParseToText<DynamicRangeLimit>(u8"high") == "<null>");

    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix(standard 25%, 75% no-limit)")
          == "dynamic-range-limit-mix(standard 25%, no-limit 75%)");
    CHECK(
      ParseToText<DynamicRangeLimit>(
        u8"dynamic-range-limit-mix(dynamic-range-limit-mix(standard 50%, constrained 50%) 10%, no-limit 90%)")
      == "dynamic-range-limit-mix(dynamic-range-limit-mix(standard 50%, constrained 50%) 10%, no-limit 90%)");

    // At least two components, each with a percentage.
    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix(standard 50%)") == "<null>");
    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix(standard, no-limit 50%)") == "<null>");
    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix(standard 101%, no-limit 50%)")
          == "<null>");
  }
}
