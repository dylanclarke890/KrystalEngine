#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Pseudo-element types", "[Style][Pseudo]")
  {
    CHECK(ParentPseudoElement(PseudoElementType::FirstLetter) == PseudoElementType::FirstLine);
    CHECK_FALSE(ParentPseudoElement(PseudoElementType::Before));
    CHECK(AllPublicPseudoElementTypes.contains(PseudoElementType::Marker));
  }
}
