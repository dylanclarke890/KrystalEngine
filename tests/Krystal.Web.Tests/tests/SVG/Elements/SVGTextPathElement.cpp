#include "Krystal.Web/SVG/Elements/SVGTextPathElement.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/Geometry/DOMPoint.hpp"

namespace krys::web::svg::tests
{
  using Catch::Approx;
  using css::tests::ResolverFixture;

  namespace
  {
    KRYS_NODISCARD SVGTextContentElement &TextPathTestElement(Document &document, DOMStringView id) noexcept
    {
      auto element = document.GetElementById(id);
      krys_assert(element);
      return Downcast<SVGTextContentElement>(Downcast<SVGElement>(*element));
    }

    KRYS_NODISCARD PointF TextPathTestStart(SVGTextContentElement &element) noexcept
    {
      auto point = element.GetStartPositionOfChar(0).ReleaseValue();
      return PointF(static_cast<float>(point->X()), static_cast<float>(point->Y()));
    }
  }

  TEST_CASE("SVGTextPathElement: the path attribute is used rather than href",
            "[SVG][SVGTextPathElement][svg:TextPathElementPathAttribute]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100>)html"
      u8R"html(<path id=p d="M 10 80 L 190 80" />)html"
      u8R"html(<text><textPath id=tp href="#p" path="M 10 50 L 190 50">abc</textPath></text></svg></body>)html"};
    auto &textPath = TextPathTestElement(*fixture.Document, u8"tp");
    CHECK(TextPathTestStart(textPath).Y() == Approx(50));

    // Without it, href's path is used.
    textPath.RemoveAttribute(u8"path");
    CHECK(TextPathTestStart(textPath).Y() == Approx(80));
    REQUIRE_FALSE(textPath.SetAttribute(u8"path", u8"M 10 30 L 190 30").HasException());
    CHECK(TextPathTestStart(textPath).Y() == Approx(30));
  }

  TEST_CASE("SVGTextPathElement: a basic shape's changes lay the text out again",
            "[SVG][SVGTextPathElement][svg:TextPathElementHrefAttribute]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=200>)html"
      u8R"html(<rect id=r x=10 y=50 width=150 height=50 />)html"
      u8R"html(<text><textPath id=tp href="#r">abc</textPath></text></svg></body>)html"};
    auto &textPath = TextPathTestElement(*fixture.Document, u8"tp");
    CHECK(TextPathTestStart(textPath).Y() == Approx(50));

    REQUIRE_FALSE(fixture.Document->GetElementById(u8"r")->SetAttribute(u8"y", u8"70").HasException());
    CHECK(TextPathTestStart(textPath).Y() == Approx(70));
  }

  TEST_CASE("SVGTextPathElement: startOffset resolves its units",
            "[SVG][SVGTextPathElement][svg:TextPathAttributes]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg width=200 height=100 style="font-size: 10px">)html"
      u8R"html(<path id=p d="M 10 80 L 190 80" />)html"
      u8R"html(<text><textPath id=a href="#p" startOffset=20>abc</textPath></text>)html"
      u8R"html(<text><textPath id=b href="#p" startOffset=2em>abc</textPath></text>)html"
      u8R"html(<text><textPath id=c href="#p" startOffset=50%>abc</textPath></text></svg></body>)html"};
    auto a = TextPathTestStart(TextPathTestElement(*fixture.Document, u8"a"));
    CHECK(TextPathTestStart(TextPathTestElement(*fixture.Document, u8"b")).X() == Approx(a.X()));
    CHECK(TextPathTestStart(TextPathTestElement(*fixture.Document, u8"c")).X() == Approx(a.X() + 70));
  }

  TEST_CASE("SVGTextPathElement: method and spacing",
            "[SVG][SVGTextPathElement][svg:InterfaceSVGTextPathElement]")
  {
    ResolverFixture fixture {
      u8"<svg><text><textPath id=tp method=stretch spacing=auto>a</textPath></text></svg>"};
    auto &textPath = Downcast<SVGTextPathElement>(TextPathTestElement(*fixture.Document, u8"tp"));
    CHECK(textPath.Method() == TextPathMethod::Stretch);
    CHECK(textPath.Spacing() == TextPathSpacing::Auto);
    CHECK(textPath.MethodAnimated().BaseVal() == SVGTextPathElement::TEXTPATH_METHODTYPE_STRETCH);

    // Invalid and absent values are the initial values, align and exact.
    REQUIRE_FALSE(textPath.SetAttribute(u8"method", u8"bogus").HasException());
    CHECK(textPath.Method() == TextPathMethod::Align);
    textPath.RemoveAttribute(u8"spacing");
    CHECK(textPath.Spacing() == TextPathSpacing::Exact);
  }
}
