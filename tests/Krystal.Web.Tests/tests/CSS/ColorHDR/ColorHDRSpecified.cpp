#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/CSS/ColorHDR/Specified/Types/DynamicRangeLimitMixFunction.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Units/PercentageUnit.hpp"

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

    // One component or more, each with a percentage.
    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix(standard 50%)")
          == "dynamic-range-limit-mix(standard 50%)");
    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix()") == "<null>");
    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix(standard, no-limit 50%)") == "<null>");
    CHECK(ParseToText<DynamicRangeLimit>(u8"dynamic-range-limit-mix(standard 101%, no-limit 50%)")
          == "<null>");
  }

  TEST_CASE("<'dynamic-range-limit'>: equality and moves", "[CSS][Color][DynamicRangeLimit]")
  {
    css::specified::DynamicRangeLimit standard {keywords::Standard {}};
    css::specified::DynamicRangeLimit noLimit {keywords::NoLimit {}};
    CHECK(standard == css::specified::DynamicRangeLimit {keywords::Standard {}});
    CHECK_FALSE(standard == noLimit);

    auto mix = []
    {
      css::specified::DynamicRangeLimitMixParameters parameters;
      parameters->emplace_back(css::specified::DynamicRangeLimitMixComponent {
        css::specified::DynamicRangeLimit {keywords::Standard {}},
        css::specified::DynamicRangeLimitMixPercentage {40_css_percentage}});
      parameters->emplace_back(css::specified::DynamicRangeLimitMixComponent {
        css::specified::DynamicRangeLimit {keywords::NoLimit {}},
        css::specified::DynamicRangeLimitMixPercentage {60_css_percentage}});
      return css::specified::DynamicRangeLimit {Indirect<css::specified::DynamicRangeLimitMixFunction> {
        css::specified::DynamicRangeLimitMixFunction {{krys::move(parameters)}}}};
    };

    auto a = mix();
    auto b = mix();
    CHECK(a == b);
    CHECK_FALSE(a == standard);

    auto isMix = krys::SwitchOn(
      a, [](const Indirect<css::specified::DynamicRangeLimitMixFunction> &) { return true; },
      [](const auto &) { return false; });
    CHECK(isMix);

    css::specified::DynamicRangeLimit moved = krys::move(a);
    CHECK(moved == b);
  }
}
