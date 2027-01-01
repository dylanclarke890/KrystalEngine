#include "Krystal.Web/SVG/Elements/SVGFEImageElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web.Tests/SVG/SVGTestUtils.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"

namespace krys::web::svg::tests
{
  using web::tests::LoaderFixture;
  using web::tests::PageInFrameFixture;
  using web::tests::RunNetworkingTasks;

  TEST_CASE("SVGFEImageElement: files and elements",
            "[SVG][SVGFEImageElement][filter-effects-1:feImageElement]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///a.svg",
                            u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="40" height="20"/>)svg",
                            u8"image/svg+xml");
    PageInFrameFixture fixture(
      u8R"html(<svg><filter><feImage id=file href="file:///a.svg" />)html"
      u8R"html(<feImage id=view href="file:///a.svg#v" /><feImage id=missing href="file:///b.svg#v" />)html"
      u8R"html(<feImage id=element href="#r" /><feImage id=later href="#none" /></filter><rect id=r /></svg>)html");
    RunNetworkingTasks();
    auto image = [&](DOMStringView id) -> const SVGFEImageElement &
    {
      return ById<SVGFEImageElement>(*fixture.Document, id);
    };

    // A file is loaded whether its URL has a fragment or not; an element of the document isn't one.
    CHECK(image(u8"file").LoadedImage());
    CHECK(image(u8"view").LoadedImage());
    CHECK_FALSE(image(u8"missing").LoadedImage());
    CHECK_FALSE(image(u8"element").LoadedImage());
    CHECK_FALSE(image(u8"later").LoadedImage());
    CHECK(loader.Strategy.Requests
          == List<utf8_string> {u8"file:///a.svg", u8"file:///a.svg#v", u8"file:///b.svg#v"});
  }
}
