#include "Krystal.Web/CSS/Values/Identifiers/PropertyIdentifier.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PropertyIdentifier", "[CSS][Generic]")
  {
    CHECK(PropertyIdentifier {PropertyId::Color} == PropertyIdentifier {PropertyId::Color});
    CHECK_FALSE(PropertyIdentifier {PropertyId::Color} == PropertyIdentifier {PropertyId::MarginTop});
  }
}
