#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/FillStroke/StrokeMiterlimit.hpp"
#include "Krystal.Web/Style/Values/FillStroke/StrokeWidth.hpp"
#include "Krystal.Web/Style/Values/Multicol/ColumnCount.hpp"
#include "Krystal.Web/Style/Values/Multicol/ColumnWidth.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style integers and their keywords",
                   "[Style][Values][KeywordAndLengthGroups]")
  {
    SECTION("column-count")
    {
      CHECK(Convert<ColumnCount>(PropertyId::ColumnCount, u8"auto").IsAuto());
      CHECK(Convert<ColumnCount>(PropertyId::ColumnCount, u8"3") == ColumnCount {ColumnCount::Value {3}});
      CHECK(Blending<ColumnCount> {}.Blend(ColumnCount {ColumnCount::Value {2}},
                                           ColumnCount {ColumnCount::Value {4}}, BlendingContext {0.5})
            == ColumnCount {ColumnCount::Value {3}});
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style lengths with keywords", "[Style][Values][KeywordAndLengthGroups]")
  {
    SECTION("column-width")
    {
      CHECK(Convert<ColumnWidth>(PropertyId::ColumnWidth, u8"auto").IsAuto());
      CHECK(Convert<ColumnWidth>(PropertyId::ColumnWidth, u8"2em").TryLength() == ColumnWidth::Length {32});
    }

    SECTION("stroke-width converts numbers to pixels")
    {
      CHECK(Serialised(Convert<StrokeWidth>(PropertyId::StrokeWidth, u8"2")) == "2px");
      CHECK(Serialised(Convert<StrokeWidth>(PropertyId::StrokeWidth, u8"5%")) == "5%");
      CHECK(Convert<StrokeMiterlimit>(PropertyId::StrokeMiterlimit, u8"6").Value.Value == 6.f);
    }
  }
}
