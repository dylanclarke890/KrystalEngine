#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/CounterStyles/Computed/CounterStyle.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Style counter styles", "[Style][Values][CounterStyles]")
  {
    css::computed::CounterStyle counter {{u8"decimal"}};
    CHECK(counter == css::KeywordId::Decimal);
    CHECK_FALSE(counter == css::KeywordId::UpperRoman);
  }
}
