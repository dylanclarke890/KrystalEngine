#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"

namespace krys::web::style::tests
{
  TEST_CASE_METHOD(BuilderFixture, "Style URL", "[Style][Values][URL]")
  {
    SECTION("An unresolved URL is completed against the document")
    {
      Document->SetUrl(net::Url {u8"https://example.com/dir/page.html"});
      auto url = ConvertCSSValueToStyle<css::computed::Url>(
        *State, *css::TypedValue<css::specified::Url>::Create(
                  css::specified::Url {.Specified = u8"image.png", .Resolved = {}, .Modifiers = {}}));
      CHECK(url.Resolved.String() == u8"https://example.com/dir/image.png");
      CHECK_FALSE(IsInvalid());
    }

    SECTION("A resolved URL is kept")
    {
      auto resolved = net::Url {u8"https://example.org/sheet/image.png"};
      auto url = ConvertCSSValueToStyle<css::computed::Url>(
        *State, *css::TypedValue<css::specified::Url>::Create(
                  css::specified::Url {.Specified = u8"image.png", .Resolved = resolved, .Modifiers = {}}));
      CHECK(url.Resolved == resolved);
    }

    SECTION("Creation and serialisation")
    {
      css::computed::Url url {.Resolved = net::Url {u8"https://example.com/a.png"}, .Modifiers = {}};
      CHECK(Created(url) == "url(\"https://example.com/a.png\")");
      CHECK(Serialised(url) == "url(\"https://example.com/a.png\")");
    }

    SECTION("Markable")
    {
      Markable<css::computed::Url> url;
      CHECK_FALSE(url);
      url = css::computed::Url {.Resolved = net::Url {u8"https://example.com/"}, .Modifiers = {}};
      CHECK(url);
    }
  }
}
