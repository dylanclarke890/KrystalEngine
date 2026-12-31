#include "Krystal.Web/CSS/Conditional/ContainerQueryEvaluator.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD std::string HeightOf(ResolverFixture &fixture, DOMStringView id)
    {
      (void)fixture.Document->UpdateLayout();
      auto *style = fixture.ById(id).BoxStyle();
      REQUIRE(style);
      return ResolverFixture::Serialised(*style, style->Height());
    }

    KRYS_NODISCARD std::string WidthOf(ResolverFixture &fixture, DOMStringView id)
    {
      (void)fixture.Document->UpdateLayout();
      auto *style = fixture.ById(id).BoxStyle();
      REQUIRE(style);
      return ResolverFixture::Serialised(*style, style->Width());
    }
  }

  TEST_CASE("ContainerQueryEvaluator: size queries", "[Style][ContainerQueryEvaluator]")
  {
    // Each layout measures the containers when it's the one in use. Documents share their settings.
    auto &settings = web::Settings::Default();
    auto restore = MakeScopeExit([&settings, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = GENERATE(false, true);
    CAPTURE(settings.UsesBoxLayout);
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      body { margin: 0 }
      #c { container-type: inline-size; width: 50% }
      #s { container-type: size; width: 100px; height: 50px }
      @container (width > 150px) { #p { height: 5px } }
      @container (width <= 150px) { #p { height: 7px } }
      @container (orientation: landscape) and (aspect-ratio > 1) { #q { height: 3px } }
      @container (height > 100px) { #q { width: 1px } }
      @container (inline-size > 0px) { #i { height: 1px } }
      #u { width: 25cqw; height: 10cqh }
    </style><div id=c><p id=p></p><p id=u></p></div><div id=s><p id=q></p></div><div><p id=i></p></div>)"};

    // The container is half the viewport's width.
    CHECK(HeightOf(fixture, u8"p") == "5px");
    CHECK(WidthOf(fixture, u8"u") == "100px");

    // Container units on an axis with no container use the small viewport's size.
    CHECK(HeightOf(fixture, u8"u") == "60px");

    // A size container answers height, orientation and aspect-ratio queries.
    CHECK(HeightOf(fixture, u8"q") == "3px");
    CHECK(WidthOf(fixture, u8"q") == "auto");

    // Without a container, a size query is unknown, so it doesn't match.
    CHECK(HeightOf(fixture, u8"i") == "auto");

    SECTION("The container's style changes")
    {
      REQUIRE_FALSE(fixture.ById(u8"c").SetAttribute(u8"style", u8"width: 100px").HasException());
      CHECK(HeightOf(fixture, u8"p") == "7px");
      CHECK(WidthOf(fixture, u8"u") == "25px");
    }

    SECTION("The container's size changes with the viewport")
    {
      fixture.Frame->View()->Resize({200, 600});
      CHECK(HeightOf(fixture, u8"p") == "7px");
      CHECK(WidthOf(fixture, u8"u") == "25px");
    }
  }

  TEST_CASE("ContainerQueryEvaluator: containers in containers and what changes their sizes",
            "[Style][ContainerQueryEvaluator]")
  {
    auto &settings = web::Settings::Default();
    auto restore = MakeScopeExit([&settings, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = GENERATE(false, true);
    CAPTURE(settings.UsesBoxLayout);
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>
      body { margin: 0 }
      #outer { container-type: inline-size; width: 400px }
      #inner { container-type: size; height: 50px; width: 50cqw }
      #p { width: 50cqw; height: 50cqh }
      @container (width < 150px) { #p { height: 7px } }
      #padded { container-type: inline-size; box-sizing: border-box; width: 200px }
      #q { width: 100cqw }
      #vertical { container-type: inline-size; writing-mode: vertical-rl; width: 80px; height: 120px }
      #r { height: 50cqh; width: 50cqi }
      #inline { container-type: inline-size }
      @container (width > 0px) { #i { height: 1px } }
    </style><div id=outer><div id=inner><p id=p></p></div></div><div id=padded><p id=q></p></div>)"
                             u8R"(<div id=vertical><p id=r></p></div><span id=inline><b id=i></b></span>)"};

    // The inner one's size is known once the outer one's is.
    CHECK(WidthOf(fixture, u8"inner") == "200px");
    CHECK(WidthOf(fixture, u8"p") == "100px");
    CHECK(HeightOf(fixture, u8"p") == "25px");
    CHECK(WidthOf(fixture, u8"q") == "200px");
    // Its lines run down, so its height is what it can be asked about.
    CHECK(HeightOf(fixture, u8"r") == "60px");
    CHECK(WidthOf(fixture, u8"r") == "60px");
    // An inline box isn't contained, so it can't be asked.
    CHECK(HeightOf(fixture, u8"i") == "auto");

    SECTION("The outer one's size changes")
    {
      REQUIRE_FALSE(fixture.ById(u8"outer").SetAttribute(u8"style", u8"width: 200px").HasException());
      CHECK(WidthOf(fixture, u8"inner") == "100px");
      CHECK(WidthOf(fixture, u8"p") == "50px");
      CHECK(HeightOf(fixture, u8"p") == "7px");
    }

    SECTION("One's content box changes and its border box doesn't")
    {
      REQUIRE_FALSE(fixture.ById(u8"padded").SetAttribute(u8"style", u8"padding: 0 30px").HasException());
      CHECK(WidthOf(fixture, u8"q") == "140px");
    }

    SECTION("It stops being one")
    {
      REQUIRE_FALSE(
        fixture.ById(u8"inner").SetAttribute(u8"style", u8"container-type: normal").HasException());
      CHECK(WidthOf(fixture, u8"p") == "200px");
      CHECK(fixture.Document->QueryContainers().size() == 4);
    }

    SECTION("It's removed")
    {
      auto outer = ShareRef(fixture.ById(u8"outer"));
      REQUIRE_FALSE(outer->ParentNode()->RemoveChild(*outer).HasException());
      (void)fixture.Document->UpdateLayout();
      CHECK(fixture.Document->QueryContainers().size() == 3);
    }
  }
}
