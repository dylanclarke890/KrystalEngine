#include "Krystal.Web/Css/Values/Units/UnitConstant.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Units/AngleUnit.hpp"
#include "Krystal.Web/Css/Values/Units/LengthUnit.hpp"
#include "Krystal.Web/Css/Values/Units/NumberUnit.hpp"
#include "Krystal.Web/Css/Values/Units/TimeUnit.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PrimitiveUnits(literals)", "[CSS][Primitives][Units]")
  {
    using namespace css::literals;

    constexpr auto length = 10_css_px;
    STATIC_CHECK(length.Value == 10.0);
    STATIC_CHECK(decltype(length)::Unit == LengthUnit::Px);
    STATIC_CHECK(decltype(1.5_css_quirky_em)::Unit == LengthUnit::QuirkyEm);

    STATIC_CHECK((10_css_px + 5).Value == 15.0);
    STATIC_CHECK((10_css_px - 2_css_px).Value == 8.0);
    STATIC_CHECK((2 * 3_css_deg).Value == 6.0);
    STATIC_CHECK((9_css_deg / 3).Value == 3.0);
    STATIC_CHECK(1_css_s < 2_css_s);
    STATIC_CHECK(-(1_css_s) == UnitConstant<TimeUnit::S> {-1.0});

    auto accumulated = 1_css_number;
    accumulated += 2;
    accumulated *= 3;
    accumulated -= 1_css_number;
    accumulated /= 2;
    CHECK(accumulated.Value == 4.0);
  }
}
