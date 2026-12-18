#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"

namespace krys::web::css::tests
{
  TEST_CASE_METHOD(BuilderFixture, "Style URL", "[Style][Values][URL]")
  {
    SECTION("An unresolved URL is completed against the document")
    {
      Document->SetUrl(net::Url {u8"https://example.com/dir/page.html"});
      auto url = css::ToComputed<css::computed::Url>(
        css::specified::Url {.Specified = u8"image.png", .Resolved = {}, .Modifiers = {}}, *Context);
      CHECK(url.Resolved.String() == u8"https://example.com/dir/image.png");
      CHECK_FALSE(IsInvalid());
    }

    SECTION("A resolved URL is kept")
    {
      auto resolved = net::Url {u8"https://example.org/sheet/image.png"};
      auto url = css::ToComputed<css::computed::Url>(
        css::specified::Url {.Specified = u8"image.png", .Resolved = resolved, .Modifiers = {}}, *Context);
      CHECK(url.Resolved == resolved);
    }

    SECTION("Creation and serialisation")
    {
      css::computed::Url url {.Resolved = net::Url {u8"https://example.com/a.png"}, .Modifiers = {}};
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
