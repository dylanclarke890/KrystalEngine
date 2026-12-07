#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Multicol/Computed/ColumnCount.hpp"
#include "Krystal.Web/Css/Modules/Multicol/Computed/ColumnWidth.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style column-count", "[Style][Values][Multicol]")
  {
    SECTION("column-count")
    {
      CHECK(Convert<css::computed::ColumnCount, PropertyId::ColumnCount>(u8"auto").IsAuto());
      CHECK(Convert<css::computed::ColumnCount, PropertyId::ColumnCount>(u8"3")
            == css::computed::ColumnCount {css::computed::ColumnCount::Value {3}});
      CHECK(Blending<css::computed::ColumnCount> {}.Blend(
              css::computed::ColumnCount {css::computed::ColumnCount::Value {2}},
              css::computed::ColumnCount {css::computed::ColumnCount::Value {4}}, BlendingContext {0.5})
            == css::computed::ColumnCount {css::computed::ColumnCount::Value {3}});
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style column-width", "[Style][Values][Multicol]")
  {
    SECTION("column-width")
    {
      CHECK(Convert<css::computed::ColumnWidth, PropertyId::ColumnWidth>(u8"auto").IsAuto());
      CHECK(Convert<css::computed::ColumnWidth, PropertyId::ColumnWidth>(u8"2em").TryLength()
            == css::computed::ColumnWidth::Length {32});
    }
  }
}
