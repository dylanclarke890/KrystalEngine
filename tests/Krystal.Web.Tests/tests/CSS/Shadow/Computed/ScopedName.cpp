#include "Krystal.Web/CSS/Shadow/Computed/ScopedName.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("TreeContext", "[Style][TreeContext]")
  {
    auto ordinal = TreeContext::Element;
    ++ordinal;
    CHECK(ordinal == TreeContext::FirstSlot);
    --ordinal;
    --ordinal;
    CHECK(ordinal == TreeContext::ContainingHost);
    STATIC_CHECK(TreeContext::ContainingHostLimit < TreeContext::ContainingHost);
    STATIC_CHECK(TreeContext::SlotLimit < TreeContext::Shadow);
  }

  TEST_CASE("ScopedName", "[Style][ScopedName]")
  {
    auto name = css::computed::ScopedName {.Name = u8"--a"};
    CHECK(name.TreeContext == TreeContext::Element);
    CHECK(name.IsIdentifier);
    CHECK(name == css::computed::ScopedName {.Name = u8"--a"});
    CHECK_FALSE(name == css::computed::ScopedName {.Name = u8"--a", .TreeContext = TreeContext::Shadow});
  }
}
