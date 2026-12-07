#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/Computed/CounterStyle.hpp"

namespace krys::web::style::tests
{
  TEST_CASE("Style counter styles", "[Style][Values][CounterStyles]")
  {
    css::computed::CounterStyle counter {{u8"decimal"}};
    CHECK(counter == css::ValueId::Decimal);
    CHECK_FALSE(counter == css::ValueId::UpperRoman);
  }
}
