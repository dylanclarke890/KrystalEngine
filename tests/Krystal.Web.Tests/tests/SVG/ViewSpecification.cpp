#include "Krystal.Web/SVG/ViewSpecification.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"

namespace krys::web::svg::tests
{
  TEST_CASE("ViewSpecification: parsing", "[SVG][ViewSpecification][svg:SVGFragmentIdentifiersDefinitions]")
  {
    auto view = ViewSpecification::Parse(u8"svgView(viewBox(0,0,200,200);preserveAspectRatio(none))");
    REQUIRE(view);
    CHECK(view->ViewBox == RectF(0, 0, 200, 200));
    REQUIRE(view->PreserveAspectRatio);
    CHECK(view->PreserveAspectRatio->Align() == Alignment::None);
    CHECK_FALSE(view->Transform);

    // Parameters come in any order, with spaces allowed; the transform follows the transform syntax.
    view = ViewSpecification::Parse(u8"svgView( transform(translate(1, 2) scale(2)) ; viewBox(0 0 10 10) )");
    REQUIRE(view);
    CHECK(view->Transform == AffineTransform(2, 0, 0, 2, 1, 2));
    CHECK(view->ViewBox == RectF(0, 0, 10, 10));

    // The deprecated zoomAndPan() is parsed and ignored.
    view = ViewSpecification::Parse(u8"svgView(zoomAndPan(magnify))");
    REQUIRE(view);
    CHECK(*view == ViewSpecification {});

    // Each parameter at most once, each valid, and nothing else.
    for (auto bad : {u8"svgView(viewBox(0,0,1,1);viewBox(0,0,2,2))", u8"svgView(viewBox(0,0,-1,1))",
                     u8"svgView(preserveAspectRatio(sideways))", u8"svgView(transform(spin(1)))",
                     u8"svgView(viewTarget(target))", u8"svgView(zoomAndPan(zoom))",
                     u8"svgView(viewBox(0,0,1,1)", u8"svgView(viewBox(0,0,1,1);)",
                     u8"svgView(viewBox(0,0,1,1)) trailing", u8"svgView()", u8"view(viewBox(0,0,1,1))"})
    {
      INFO(std::string(bad, bad + std::char_traits<char8>::length(bad)));
      CHECK_FALSE(ViewSpecification::Parse(bad));
    }
  }

  TEST_CASE("ViewSpecification: parsing a media fragment's rectangle",
            "[SVG][ViewSpecification][svg:SVGFragmentIdentifiersDefinitions]")
  {
    auto view = [](DOMStringView fragment)
    {
      return ViewSpecification::ParseSpaceSegment(fragment, {200, 100});
    };
    CHECK(view(u8"xywh=10,20,30,40") == ViewSpecification {.ViewBox = RectF(10, 20, 30, 40)});
    CHECK(view(u8"xywh=pixel:10,20,30,40") == ViewSpecification {.ViewBox = RectF(10, 20, 30, 40)});
    CHECK(view(u8"xywh=percent:25,50,50,25") == ViewSpecification {.ViewBox = RectF(50, 50, 100, 25)});

    for (auto bad :
         {u8"xywh=", u8"xywh=1,2,3", u8"xywh=1,2,3,4,5", u8"xywh=0,0,0,10", u8"xywh=0,0,10,0",
          u8"xywh=0,0,-1,10", u8"xywh=cm:0,0,1,1", u8"xywh=percent:", u8"xywh:0,0,1,1", u8"t=1", u8""})
    {
      INFO(std::string(bad, bad + std::char_traits<char8>::length(bad)));
      CHECK_FALSE(view(bad));
    }
  }

  TEST_CASE("SVGFitToViewBox: parsing viewBox", "[SVG][SVGFitToViewBox][svg:ViewBoxAttribute]")
  {
    CHECK(SVGFitToViewBox::ParseViewBox(u8"0 0 100 50") == RectF(0, 0, 100, 50));
    CHECK(SVGFitToViewBox::ParseViewBox(u8" -1,2 , 3 4 ") == RectF(-1, 2, 3, 4));
    // A width or height of zero is valid (and disables rendering); a negative one isn't.
    CHECK(SVGFitToViewBox::ParseViewBox(u8"0 0 0 10") == RectF(0, 0, 0, 10));
    CHECK_FALSE(SVGFitToViewBox::ParseViewBox(u8"0 0 -1 10"));
    CHECK_FALSE(SVGFitToViewBox::ParseViewBox(u8"0 0 10 -1"));
    CHECK_FALSE(SVGFitToViewBox::ParseViewBox(u8"0 0 10"));
    CHECK_FALSE(SVGFitToViewBox::ParseViewBox(u8"0 0 10 10 10"));
    CHECK_FALSE(SVGFitToViewBox::ParseViewBox(u8"0 0 10 10,"));
    CHECK_FALSE(SVGFitToViewBox::ParseViewBox(u8""));
  }
}
