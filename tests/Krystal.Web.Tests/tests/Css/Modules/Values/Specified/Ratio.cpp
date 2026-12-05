#include "Krystal.Web/Css/Modules/Values/Specified/Ratio.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Ratio(defaults)", "[CSS][Primitives][Ratio]")
  {
    css::specified::Ratio ratio {2_css_number};

    CHECK(get<0>(ratio) == 2_css_number);
    CHECK(get<1>(ratio) == 1_css_number);
  }

  TEST_CASE("Ratio(equality)", "[CSS][Primitives][Ratio]")
  {
    CHECK(css::specified::Ratio {16_css_number, 9_css_number}
          == css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(css::specified::Ratio {2_css_number} == css::specified::Ratio {2_css_number, 1_css_number});
    CHECK_FALSE(css::specified::Ratio {16_css_number, 9_css_number}
                == css::specified::Ratio {9_css_number, 16_css_number});
  }

  TEST_CASE("Ratio(Serialise)", "[CSS][Primitives][Ratio]")
  {
    const auto &context = DefaultSerialisationContext();

    CHECK(Serialise(context, css::specified::Ratio {16_css_number, 9_css_number}) == u8"16 / 9");
    CHECK(Serialise(context, css::specified::Ratio {1.5_css_number, 0.5_css_number}) == u8"1.5 / 0.5");
    // The denominator is always serialised, even when it was omitted.
    CHECK(Serialise(context, css::specified::Ratio {2_css_number}) == u8"2 / 1");
  }

  TEST_CASE("Ratio(VisitValueChildren)", "[CSS][Primitives][Ratio]")
  {
    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };

    CHECK(VisitValueChildren(visitor, css::specified::Ratio {16_css_number, 9_css_number})
          == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
