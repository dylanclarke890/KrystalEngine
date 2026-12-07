#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/StylePropertiesTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedStorage.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("NumericVariant", "[CSS][Primitives][NumericVariant]")
  {
    using specified::LineHeight;
    using Number = specified::Number<NonNegative>;
    using Length = specified::LengthPercentage<NonNegativeUnzoomed>;

    SECTION("Each alternative")
    {
      LineHeight normal {keywords::Normal {}};
      CHECK(HoldsAlternative<keywords::Normal>(normal));
      CHECK_FALSE(HoldsAlternative<Number>(normal));
      CHECK(SerialiseForTest(normal) == u8"normal");

      LineHeight number {Number {1.5}};
      CHECK(number.TryGet<Number>() == Number {1.5});
      CHECK_FALSE(number.TryGet<Length>());
      CHECK(SerialiseForTest(number) == u8"1.5");

      // Every unit, the first and last of which are next to other alternatives' tags.
      for (auto unit = 0uz; unit < Length::UnitTraits::Count; ++unit)
      {
        Length length {typename Length::Raw {static_cast<typename Length::UnitType>(unit), 2.0}};
        LineHeight value {length};
        CHECK(value.TryGet<Length>() == length);
        CHECK_FALSE(value.TryGet<Number>());
        CHECK(SerialiseForTest(value) == SerialiseForTest(length));
      }
    }

    SECTION("Equality, copies and moves")
    {
      LineHeight number {Number {2.0}};
      LineHeight length {Length {LengthPercentageUnit::Px, 2.0}};
      CHECK(number == LineHeight {Number {2.0}});
      CHECK_FALSE(number == LineHeight {Number {3.0}});
      // The same number of another type or unit is another value.
      CHECK_FALSE(number == length);
      CHECK_FALSE(length == LineHeight {Length {LengthPercentageUnit::Percentage, 2.0}});

      auto copy = length;
      CHECK(copy == length);
      copy = number;
      CHECK(copy == number);
      auto moved = krys::move(copy);
      CHECK(moved == number);
    }

    SECTION("calc()")
    {
      auto parse = [](utf8_stringview text)
      {
        auto property =
          ParseDeclarations(u8"line-height: " + utf8_string {text})->GetProperty(PropertyId::LineHeight);
        REQUIRE(property);
        return property->Get<LineHeight>();
      };
      auto length = parse(u8"calc(1em + 10px)");
      REQUIRE(length.TryGet<Length>());
      CHECK(length.TryGet<Length>()->GetCalc());
      CHECK(SerialiseForTest(length) == u8"calc(1em + 10px)");
      auto number = parse(u8"calc(1 + 2 * sign(1em - 1px))");
      CHECK(number.TryGet<Number>());
      CHECK_FALSE(number == length);
      CHECK(length == parse(u8"calc(1em + 10px)"));

      // The calculation is shared, and outlives the value it came from.
      auto copy = length;
      length = LineHeight {keywords::Normal {}};
      CHECK(SerialiseForTest(copy) == u8"calc(1em + 10px)");
      copy = krys::move(number);
      CHECK(copy.TryGet<Number>());
    }
  }
}
