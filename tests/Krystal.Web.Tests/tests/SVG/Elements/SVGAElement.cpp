#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/Loader/NavigationTestUtils.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/DOM/Collections/DOMTokenList.hpp"
#include "Krystal.Web/HTML/Elements/Algorithms/HyperlinkAlgorithms.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDetailsElement.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGTransformableContainer.hpp"

namespace krys::web::svg::tests
{
  using web::tests::NavigationFixture;

  namespace
  {
    void DispatchClick(web::Element &target, int16 button = 0) noexcept
    {
      MouseEventInit init;
      init.Bubbles = true;
      init.Cancelable = true;
      init.Composed = true;
      init.Button = button;
      auto type = button == 0 ? DOMStringAtom(u8"click") : DOMStringAtom(u8"auxclick");
      (void)target.DispatchEvent(*CreateRef<MouseEvent>(type, init));
    }

    KRYS_NODISCARD SVGAElement &AById(NavigationFixture &fixture, DOMStringView id) noexcept
    {
      return Downcast<SVGAElement>(Downcast<SVGElement>(fixture.ById(id)));
    }
  }

  TEST_CASE("SVGAElement: a link is focusable", "[SVG][SVGAElement][html:focusable-area]")
  {
    // As Chrome: a link, and an element with a tabindex, but not an `<a>` without href.
    NavigationFixture fixture(
      u8R"(<svg><a id=link href="#x"><rect width=10 height=10 /></a><a id=xlink xlink:href="#x"><rect /></a>
      <a id=plain><rect width=10 height=10 /></a><a id=tab tabindex=0><rect width=10 height=10 /></a></svg>)");
    fixture.Document->UpdateStyleIfNeeded();
    (void)fixture.Document->UpdateLayout();

    auto focused = [&](DOMStringView id)
    {
      auto &element = Downcast<SVGElement>(fixture.ById(id));
      element.Focus();
      return fixture.Document->FocusedElement() == &element;
    };
    CHECK(focused(u8"link"));
    CHECK(html::FocusAlgorithms::IsSequentiallyFocusable(fixture.ById(u8"link")));
    CHECK(focused(u8"xlink"));
    CHECK(focused(u8"tab"));
    CHECK_FALSE(focused(u8"plain"));
    CHECK_FALSE(html::FocusAlgorithms::IsSequentiallyFocusable(fixture.ById(u8"plain")));
  }

  TEST_CASE("SVGAElement: a click follows the link", "[SVG][SVGAElement]")
  {
    NavigationFixture fixture(
      u8R"(<svg><a id=a href="next.html"><rect id=inner width=10 height=10 /></a><a id=plain><rect /></a>
      <a id=xlink xlink:href="x.html" xlink:show=new><rect /></a>
      <a id=blank href="https://other.test/" target=_blank rel=opener><rect /></a>
      <a id=noopener href="y.html" target=results rel="noreferrer"><rect /></a></svg>)");

    SECTION("the host is asked, with the action")
    {
      DispatchClick(fixture.ById(u8"inner"));
      REQUIRE(fixture.Navigations().size() == 1);
      auto &navigation = fixture.Navigations()[0];
      CHECK(navigation.Url == "https://example.com/dir/next.html");
      CHECK_FALSE(navigation.IsNewWindow);
      CHECK(navigation.Action.Type() == NavigationType::LinkClicked);
      CHECK(navigation.Action.SourceElement() == &fixture.ById(u8"a"));
    }

    SECTION("a link without href isn't followed")
    {
      DispatchClick(fixture.ById(u8"plain"));
      CHECK(fixture.Navigations().empty());
    }

    SECTION("xlink:href, and xlink:show=new opens a new window")
    {
      DispatchClick(fixture.ById(u8"xlink"));
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK(fixture.Navigations()[0].Url == "https://example.com/dir/x.html");
      CHECK(fixture.Navigations()[0].IsNewWindow);
      CHECK(fixture.Navigations()[0].NewWindowName == "_blank");
    }

    SECTION("targets and link types")
    {
      DispatchClick(fixture.ById(u8"blank"));
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK(fixture.Navigations()[0].NewWindowName == "_blank");

      DispatchClick(fixture.ById(u8"noopener"));
      REQUIRE(fixture.Navigations().size() == 2);
      CHECK(fixture.Navigations()[1].NewWindowName == "results");
    }

    SECTION("other buttons' clicks are followed too")
    {
      DispatchClick(fixture.ById(u8"inner"), 1);
      CHECK(fixture.Navigations().size() == 1);
    }
  }

  TEST_CASE("SVGAElement: the element", "[SVG][SVGAElement][svg:InterfaceSVGAElement]")
  {
    NavigationFixture fixture(
      u8R"(<details><summary id=summary><svg><a id=a href="x.html" target=t rel="noopener other"><rect id=r width=10 height=10 />)"
      u8R"(<a id=nested href="y.html"><rect /></a></a></svg></summary></details>)");
    (void)fixture.Document->UpdateLayout();
    auto &a = AById(fixture, u8"a");

    CHECK(a.Target() == u8"t");
    CHECK(css::IsLink(a));
    CHECK(a.RelList().Length() == 2);
    CHECK(a.RelList().Supports(u8"noopener").Value());
    CHECK_FALSE(a.RelList().Supports(u8"other").Value());

    // The attributes SVG 2 reflects as HTML's <a> does.
    a.Download(u8"file.svg");
    CHECK(a.GetAttribute(u8"download") == u8"file.svg");
    CHECK(a.Download() == u8"file.svg");
    a.Ping(u8"https://example.com/ping");
    CHECK(a.Ping() == u8"https://example.com/ping");
    a.HrefLang(u8"fr");
    CHECK(a.HrefLang() == u8"fr");
    a.Type(u8"image/svg+xml");
    CHECK(a.Type() == u8"image/svg+xml");
    CHECK(a.ReferrerPolicy() == u8"");
    a.ReferrerPolicy(u8"NO-REFERRER");
    CHECK(a.ReferrerPolicy() == u8"no-referrer");
    a.ReferrerPolicy(u8"bogus");
    CHECK(a.ReferrerPolicy() == u8"");

    // rel says how the link is followed, as it is now.
    CHECK(a.Rel() == u8"noopener other");
    a.Rel(u8"noreferrer");
    CHECK(html::HyperlinkAlgorithms::HyperlinkReferrerPolicy(a) == ReferrerPolicy::NoReferrer);
    CHECK(a.RelList().Length() == 1);
    a.Rel(u8"");
    CHECK(html::HyperlinkAlgorithms::HyperlinkReferrerPolicy(a) == ReferrerPolicy::EmptyString);

    // A change to target goes through the element's attribute change steps, as any change does.
    REQUIRE_FALSE(a.SetAttribute(u8"target", u8"u").HasException());
    CHECK(a.Target() == u8"u");
    CHECK(a.TargetAnimated().BaseVal() == u8"u");
    REQUIRE_FALSE(a.SetAttribute(u8"target", u8"t").HasException());

    // It renders as a group; an <a> in an <a> isn't rendered.
    CHECK(Is<LegacyRenderSVGTransformableContainer>(a.Renderer()));
    CHECK(fixture.ById(u8"nested").Renderer() == nullptr);

    // Clicking a link in a summary follows it rather than toggling the details.
    DispatchClick(fixture.ById(u8"r"));
    CHECK(fixture.Navigations().size() == 1);
    auto &details =
      Downcast<HTMLDetailsElement>(*fixture.Document->QuerySelector(u8"details").ReleaseValue());
    CHECK_FALSE(details.Open());
  }
}
