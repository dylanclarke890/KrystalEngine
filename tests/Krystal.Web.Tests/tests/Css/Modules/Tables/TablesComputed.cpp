#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/BorderCollapse.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/BorderSpacing.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/CaptionSide.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/EmptyCells.hpp"
#include "Krystal.Web/Css/Modules/Tables/Computed/TableLayout.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include <algorithm>

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style border-spacing", "[Style][Values][Tables]")
  {
    auto single = Convert<css::computed::BorderSpacing>(PropertyId::BorderSpacing, u8"4px");
    CHECK(single == css::computed::BorderSpacing {4_css_px, 4_css_px});
    CHECK(Serialised(single) == "4px");
    CHECK(Created(single) == "4px");

    auto pair = Convert<css::computed::BorderSpacing>(PropertyId::BorderSpacing, u8"4px 2px");
    CHECK(pair.Width() == 4_css_px);
    CHECK(pair.Height() == 2_css_px);
    CHECK(Serialised(pair) == "4px 2px");
    CHECK(Created(pair) == "4px 2px");

    CHECK(ComputedStyle::InitialBorderSpacing() == css::computed::BorderSpacing {0_css_px});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style table keywords", "[Style][Values][Tables]")
  {
    namespace computed = css::computed;

    auto roundTrips = []<typename T>(std::initializer_list<T> values)
    {
      return std::ranges::all_of(values, [](T value) { return FromValueId<T>(ToValueId(value)) == value; });
    };

    SECTION("border-collapse")
    {
      CHECK(Convert<computed::BorderCollapse>(PropertyId::BorderCollapse, u8"collapse")
            == computed::BorderCollapse::Collapse);
      CHECK(roundTrips({computed::BorderCollapse::Separate, computed::BorderCollapse::Collapse}));
      CHECK(Serialised(computed::BorderCollapse::Separate) == "separate");
    }

    SECTION("caption-side")
    {
      CHECK(Convert<computed::CaptionSide>(PropertyId::CaptionSide, u8"bottom")
            == computed::CaptionSide::Bottom);
      CHECK(roundTrips({computed::CaptionSide::Top, computed::CaptionSide::Bottom}));
      CHECK(Serialised(computed::CaptionSide::Top) == "top");
    }

    SECTION("empty-cells")
    {
      CHECK(Convert<computed::EmptyCells>(PropertyId::EmptyCells, u8"hide") == computed::EmptyCells::Hide);
      CHECK(roundTrips({computed::EmptyCells::Show, computed::EmptyCells::Hide}));
      CHECK(Serialised(computed::EmptyCells::Hide) == "hide");
    }

    SECTION("table-layout")
    {
      CHECK(Convert<computed::TableLayout>(PropertyId::TableLayout, u8"fixed")
            == computed::TableLayout::Fixed);
      CHECK(roundTrips({computed::TableLayout::Auto, computed::TableLayout::Fixed}));
      CHECK(Serialised(computed::TableLayout::Auto) == "auto");
    }
  }
}
