#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Image.Tests/TestImages.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web.Tests/StringTestUtils.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/SVG/Animation/SMILTimeContainer.hpp"
#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"
#include <array>

namespace krys::web::svg::tests
{
  using web::tests::Contains;
  using web::tests::LoaderFixture;
  using web::tests::LoadEvents;
  using web::tests::PageInFrameFixture;
  using web::tests::RunNetworkingTasks;

  namespace
  {
    constexpr utf8_stringview GreenRect =
      u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="40" height="20">)svg"
      u8R"svg(<rect width="40" height="20" fill="green"/></svg>)svg";

    KRYS_NODISCARD HTMLImageElement &HTMLImageById(PageInFrameFixture &fixture, DOMStringView id) noexcept
    {
      return Downcast<HTMLImageElement>(Downcast<HTMLElement>(fixture.ById(id)));
    }

    KRYS_NODISCARD SVGImage *SVGImageOf(HTMLImageElement &image) noexcept
    {
      auto *cachedImage = image.GetCachedImage();
      return cachedImage ? DynamicDowncast<SVGImage>(cachedImage->GetImage()) : nullptr;
    }
  }

  TEST_CASE("SVGImage: an SVG file in an <img> draws its document", "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///a.svg", GreenRect, u8"image/svg+xml");
    PageInFrameFixture fixture(u8R"html(<body style="margin: 0"><img id=i src="file:///a.svg">)html"
                               u8R"html(<img id=wide src="file:///a.svg" width=80></body>)html");
    RunNetworkingTasks();

    auto &image = HTMLImageById(fixture, u8"i");
    auto *svgImage = SVGImageOf(image);
    REQUIRE(svgImage);
    CHECK(svgImage->Size() == SizeF(40, 20));
    CHECK(image.NaturalWidth() == 40);
    CHECK(image.NaturalHeight() == 20);
    auto root = svgImage->RootElement();
    REQUIRE(root);
    CHECK(root->NodeDocument().ContentType() == u8"image/svg+xml");

    // Each image is drawn at its own size: its own container, with the document laid out at that size.
    (void)fixture.Document->UpdateLayout();
    auto *renderer = DynamicDowncast<RenderBox>(image.Renderer());
    REQUIRE(renderer);
    CHECK(renderer->Size() == LayoutSize(40, 20));
    auto *forContainer = image.GetCachedImage()->ImageForRenderer(renderer);
    CHECK(Is<SVGImageForContainer>(*forContainer));
    CHECK(forContainer->Size() == SizeF(40, 20));

    auto &wide = HTMLImageById(fixture, u8"wide");
    auto *wideRenderer = DynamicDowncast<RenderBox>(wide.Renderer());
    REQUIRE(wideRenderer);
    CHECK(wideRenderer->Size() == LayoutSize(80, 40));
    CHECK(wide.GetCachedImage()->ImageForRenderer(wideRenderer)->Size() == SizeF(80, 40));

    auto painted = fixture.Painted();
    CHECK(Contains(painted, u8"(color #008000)"));
    CHECK(Contains(painted, u8"(rect at (40,0) size 80x40)"));
  }

  TEST_CASE("SVGImage: an SVG image without a size takes its aspect ratio from its view box",
            "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///ratio.svg",
                            u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 10 5"/>)svg",
                            u8"image/svg+xml");
    PageInFrameFixture fixture(
      u8R"html(<body style="margin: 0"><img id=i src="file:///ratio.svg" width=60>)html", {400, 300});
    RunNetworkingTasks();

    auto &image = HTMLImageById(fixture, u8"i");
    auto *svgImage = SVGImageOf(image);
    REQUIRE(svgImage);
    // Without a width or height, the image's own size is its view box's.
    CHECK(svgImage->Size() == SizeF(10, 5));
    (void)fixture.Document->UpdateLayout();
    auto *renderer = DynamicDowncast<RenderBox>(image.Renderer());
    REQUIRE(renderer);
    CHECK(renderer->Size() == LayoutSize(60, 30));
  }

  TEST_CASE("SVGImage: a sized SVG image without a view box synthesises one", "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///a.svg", GreenRect, u8"image/svg+xml");
    PageInFrameFixture fixture(u8R"html(<img id=i src="file:///a.svg">)html");
    RunNetworkingTasks();

    auto *svgImage = SVGImageOf(HTMLImageById(fixture, u8"i"));
    REQUIRE(svgImage);
    auto root = svgImage->RootElement();
    REQUIRE(root);
    CHECK(root->ViewBox().IsEmpty());
    CHECK(root->CurrentViewBoxRect() == RectF(0, 0, 40, 20));
    CHECK(IsInSVGImage(root.get()));
    CHECK_FALSE(IsInSVGImage(&HTMLImageById(fixture, u8"i")));
  }

  TEST_CASE("SVGImage: an SVG image's animations run in the rendering update of the frame showing it",
            "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(
      u8"file:///moving.svg",
      u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="40" height="20"><rect id="r" width="10")svg"
      u8R"svg( height="10"><animate attributeName="x" from="0" to="100" dur="1s"/></rect></svg>)svg",
      u8"image/svg+xml");
    PageInFrameFixture fixture(u8R"html(<img id=i src="file:///moving.svg">)html");
    RunNetworkingTasks();

    auto *svgImage = SVGImageOf(HTMLImageById(fixture, u8"i"));
    REQUIRE(svgImage);
    auto root = svgImage->RootElement();
    REQUIRE(root);
    auto *frame = fixture.Frame.get();
    (void)fixture.Document->UpdateLayout();
    frame->UpdateRendering();
    svgImage->StartAnimation();
    html::EventLoop::Current().RunUntilIdle();
    REQUIRE(root->TimeContainer().IsActive());
    auto rectElement = root->NodeDocument().GetElementById(u8"r");
    REQUIRE(rectElement);
    auto &rect = Downcast<SVGRectElement>(Downcast<SVGElement>(*rectElement));

    // The image's page asks the page showing it for its rendering updates, and is updated in them.
    for (int i = 0; i < 2; ++i)
    {
      CHECK(frame->IsRenderingUpdateScheduled());
      auto x = rect.X().Factor();
      frame->UpdateRendering();
      CHECK(rect.X().Factor() > x);
    }

    // Held by the page showing it, the image's animations pause, and play again after.
    frame->SetImageAnimationEnabled(false);
    CHECK(root->AnimationsPaused());
    CHECK_FALSE(SVGImageOf(HTMLImageById(fixture, u8"i"))->GetImageObserver()->AllowsAnimation(*svgImage));
    frame->SetImageAnimationEnabled(true);
    CHECK_FALSE(root->AnimationsPaused());
  }

  TEST_CASE("SVGImage: an SVG image loads nothing but data: URLs and has no links", "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(
      u8"file:///links.svg",
      u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="10" height="10"><a id="a" href="file:///x">)svg"
      u8R"svg(<image id="external" href="file:///b.png" width="5" height="5"/></a></svg>)svg",
      u8"image/svg+xml");
    PageInFrameFixture fixture(u8R"html(<img id=i src="file:///links.svg">)html");
    RunNetworkingTasks();

    auto *svgImage = SVGImageOf(HTMLImageById(fixture, u8"i"));
    REQUIRE(svgImage);
    CHECK(loader.Strategy.Requests == List<utf8_string> {u8"file:///links.svg"});

    auto &document = svgImage->RootElement()->NodeDocument();
    auto link = document.GetElementById(u8"a");
    REQUIRE(link);
    CHECK_FALSE(css::IsLink(*link));
  }

  TEST_CASE("SVGImage: an SVG background image draws", "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///a.svg", GreenRect, u8"image/svg+xml");
    PageInFrameFixture fixture(
      u8R"html(<body style="margin: 0"><div style="width: 40px; height: 20px; )html"
      u8R"html(background-image: url(file:///a.svg); background-repeat: no-repeat"></div></body>)html");
    RunNetworkingTasks();

    auto painted = fixture.Painted();
    CHECK(Contains(painted, u8"(color #008000)"));
  }

  TEST_CASE("SVGImage: an SVG image takes its loader's settings and the dark appearance of what shows it",
            "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(
      u8"file:///scheme.svg",
      u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="40" height="20"><style>rect { fill: red })svg"
      u8R"svg( @media (prefers-color-scheme: dark) { rect { fill: lime } }</style>)svg"
      u8R"svg(<rect width="40" height="20"/></svg>)svg",
      u8"image/svg+xml");
    auto frame = web::Frame::Create();
    frame->SetUseDarkAppearance(true);
    PageInFrameFixture fixture(*frame, u8R"html(<body style="margin: 0"></body>)html");

    auto settings = Settings::Create();
    fixture.Document->SetSettings(Ref<Settings>(settings));
    auto image = fixture.Document->CreateElement(u8"img").ReleaseValue();
    REQUIRE_FALSE(image->SetAttribute(u8"id", u8"i").HasException());
    REQUIRE_FALSE(image->SetAttribute(u8"src", u8"file:///scheme.svg").HasException());
    REQUIRE_FALSE(fixture.Document->Body()->AppendChild(*image).HasException());
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();

    auto *svgImage = SVGImageOf(HTMLImageById(fixture, u8"i"));
    REQUIRE(svgImage);
    auto root = svgImage->RootElement();
    REQUIRE(root);
    CHECK(&root->NodeDocument().GetSettings() == settings.get());
    auto painted = fixture.Painted();
    CHECK(Contains(painted, u8"(color #00FF00)"));
    CHECK_FALSE(Contains(painted, u8"(color #FF0000)"));
  }

  TEST_CASE("SVGImage: natural dimensions", "[SVG][SVGImage][svg:SizingSVGInCSS]")
  {
    LoaderFixture loader;

    struct Case
    {
      utf8_stringview Attributes;
      ImageNaturalDimensions Natural;
    };

    const auto cases = std::to_array<Case>({
      {u8"viewBox='0 0 100 50'", {.Ratio = {100, 50}}},
      {u8"viewBox='0 0 100 50' preserveAspectRatio='none'", {.Ratio = {100, 50}}},
      {u8"width='100' height='100' viewBox='0 0 100 50'",
       {.Width = 100.f, .Height = 100.f, .Ratio = {100, 100}}},
      {u8"width='100' viewBox='0 0 100 50'", {.Width = 100.f, .Ratio = {100, 50}}},
      {u8"height='40' viewBox='0 0 100 50'", {.Height = 40.f, .Ratio = {100, 50}}},
      {u8"width='100'", {.Width = 100.f}},
      {u8"height='40'", {.Height = 40.f}},
      {u8"", {}},
      {u8"width='0' height='40'", {.Width = 0.f, .Height = 40.f}},
      {u8"width='2em' height='1in'", {.Width = 32.f, .Height = 96.f, .Ratio = {32, 96}}},
      // Percentages depend on what shows it, and its style isn't its natural size.
      {u8"width='50%' height='50%' viewBox='0 0 100 50'", {.Ratio = {100, 50}}},
      {u8"style='width:10px;height:10px'", {}},
    });
    auto numbered = [](utf8_stringview before, size_t number, utf8_stringview after = u8"") -> utf8_string
    {
      StringBuilder builder;
      builder.Append(before, number, after);
      return krys::move(builder).ToString();
    };
    auto markup = utf8_string {};
    for (size_t i = 0; i < cases.size(); ++i)
    {
      auto name = numbered(u8"file:///", i, u8".svg");
      auto text = utf8_string(u8"<svg xmlns='http://www.w3.org/2000/svg' ");
      text += cases[i].Attributes;
      text += u8"/>";
      loader.Strategy.AddText(name, text, u8"image/svg+xml");
      markup += numbered(u8"<img id=i", i, u8" src=") + name + u8">";
    }
    PageInFrameFixture fixture(krys::move(markup));
    RunNetworkingTasks();
    for (size_t i = 0; i < cases.size(); ++i)
    {
      INFO(css::tests::ToNarrow(cases[i].Attributes));
      auto *image = SVGImageOf(HTMLImageById(fixture, numbered(u8"i", i)));
      REQUIRE(image);
      auto natural = image->NaturalDimensions();
      CHECK(natural.Width == cases[i].Natural.Width);
      CHECK(natural.Height == cases[i].Natural.Height);
      if (cases[i].Natural.Ratio.IsEmpty())
      {
        CHECK(natural.Ratio.IsEmpty());
      }
      else
      {
        CHECK(natural.Ratio == cases[i].Natural.Ratio);
      }
    }
  }

  TEST_CASE("SVGImage: views", "[SVG][SVGImage][svg:SVGFragmentIdentifiers]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///ratio.svg",
                            u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 50">)svg"
                            u8R"svg(<view id="v" viewBox="0 0 30 30"/></svg>)svg",
                            u8"image/svg+xml");
    loader.Strategy.AddText(u8"file:///sized.svg",
                            u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="80" height="20">)svg"
                            u8R"svg(<view id="v" viewBox="0 0 30 30"/></svg>)svg",
                            u8"image/svg+xml");
    PageInFrameFixture fixture(
      u8R"html(<img id=ratio src="file:///ratio.svg"><img id=sized src="file:///sized.svg">)html");
    RunNetworkingTasks();
    auto *ratio = SVGImageOf(HTMLImageById(fixture, u8"ratio"));
    auto *sized = SVGImageOf(HTMLImageById(fixture, u8"sized"));
    REQUIRE((ratio && sized));

    // The view's view box is the image's natural ratio, unless it has a width and a height.
    auto view = net::Url {u8"file:///ratio.svg#v"};
    auto whole = net::Url {u8"file:///ratio.svg"};
    CHECK(ratio->NaturalDimensionsFor(view) == ImageNaturalDimensions {.Ratio = {30, 30}});
    CHECK(ratio->ViewBoxFor(view) == RectF(0, 0, 30, 30));
    CHECK(ratio->NaturalDimensionsFor(whole) == ImageNaturalDimensions {.Ratio = {100, 50}});
    CHECK(ratio->ViewBoxFor(whole) == RectF(0, 0, 100, 50));
    CHECK(sized->NaturalDimensionsFor(view)
          == ImageNaturalDimensions {.Width = 80.f, .Height = 20.f, .Ratio = {80, 20}});
    CHECK(sized->ViewBoxFor(view) == RectF(0, 0, 30, 30));
    CHECK(sized->ViewBoxFor(whole) == RectF(0, 0, 80, 20));
  }

  TEST_CASE("SVGImage: an image drawn at sizes that differ in one axis", "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///fill.svg",
                            u8R"svg(<svg xmlns="http://www.w3.org/2000/svg">)svg"
                            u8R"svg(<rect width="100%" height="100%" fill="green"/></svg>)svg",
                            u8"image/svg+xml");
    PageInFrameFixture fixture(
      u8R"html(<style>body { margin: 0 } img { display: block }</style>)html"
      u8R"html(<img src="file:///fill.svg" width=60 height=10><img src="file:///fill.svg" width=60 height=30>)html"
      u8R"html(<img src="file:///fill.svg" width=40 height=30>)html");
    RunNetworkingTasks();

    // It's laid out again for each.
    auto painted = fixture.Painted();
    CHECK(Contains(painted, u8"(rect at (0,0) size 60x10)"));
    CHECK(Contains(painted, u8"(rect at (0,0) size 60x30)"));
    CHECK(Contains(painted, u8"(rect at (0,0) size 40x30)"));
  }

  TEST_CASE("SVGImage: an SVG image fills what shows it, whatever its root's own CSS sizes",
            "[SVG][SVGImage]")
  {
    LoaderFixture loader;
    loader.Strategy.AddText(
      u8"file:///fill.svg",
      u8R"svg(<svg xmlns="http://www.w3.org/2000/svg" )svg"
      u8R"svg(style="width: 10px; min-height: 90px; max-width: 5px; box-sizing: border-box">)svg"
      u8R"svg(<rect width="100%" height="100%" fill="green"/></svg>)svg",
      u8"image/svg+xml");
    PageInFrameFixture fixture(u8R"html(<img id=i src="file:///fill.svg" width=60 height=10>)html");
    RunNetworkingTasks();
    auto painted = fixture.Painted();
    CHECK(Contains(painted, u8"(color #008000)"));
    CHECK(Contains(painted, u8"(rect at (0,0) size 60x10)"));

    // The image's document is laid out by the same engine as the page's.
    auto *svgImage = SVGImageOf(HTMLImageById(fixture, u8"i"));
    REQUIRE(svgImage);
    CHECK((painting::PlacementOf(*svgImage->RootElement()) != nullptr)
          == fixture.Document->GetSettings().UsesBoxLayout);
  }

  TEST_CASE("SVGImage: an SVG image has no scrollbars", "[SVG][SVGImage]")
  {
    // Not even if its root's margins, borders or padding make it larger than what shows it.
    LoaderFixture loader;
    for (auto style : {u8"padding-right:30px", u8"border:10px solid red", u8"margin:10px"})
    {
      INFO(css::tests::ToNarrow(style));
      auto text = utf8_string(u8"<svg xmlns='http://www.w3.org/2000/svg' width='50' height='50' style='");
      text += style;
      text += u8"'/>";
      auto url = utf8_string(u8"file:///");
      url += style;
      loader.Strategy.AddText(net::Url(url).String(), text, u8"image/svg+xml");
      PageInFrameFixture fixture(u8"<img id=i src=\"" + url + u8"\">");
      RunNetworkingTasks();
      auto &image = HTMLImageById(fixture, u8"i");
      (void)fixture.Painted();
      auto *svgImage = SVGImageOf(image);
      REQUIRE(svgImage);
      const auto &view = *svgImage->RootElement()->NodeDocument().View();
      CHECK_FALSE(view.HorizontalScrollbar());
      CHECK_FALSE(view.VerticalScrollbar());
    }
  }

  // FIXME: An SVG image should have loaded only once what it shows has.
  TEST_CASE("SVGImage: an SVG image has loaded once the images in it have", "[SVG][SVGImage][!shouldfail]")
  {
    LoaderFixture loader;
    auto showing = [](utf8_stringview url)
    {
      auto text = utf8_string(u8"<svg xmlns='http://www.w3.org/2000/svg'><image id='inner' href=\"");
      text += url;
      text += u8"\"/></svg>";
      return text;
    };
    auto picture = utf8_string(u8"data:image/png;base64,");
    picture += img::tests::images::PNGBase64;
    auto inner = utf8_string(u8"data:image/svg+xml,");
    for (auto character : showing(picture))
    {
      switch (character)
      {
        case u8'"': inner += u8"%22"; break;
        case u8'<': inner += u8"%3C"; break;
        case u8'>': inner += u8"%3E"; break;
        default:    inner += character; break;
      }
    }
    loader.Strategy.AddText(u8"file:///outer.svg", showing(inner), u8"image/svg+xml");
    PageInFrameFixture fixture(u8R"html(<img id=i src="file:///outer.svg">)html");
    auto &image = HTMLImageById(fixture, u8"i");
    auto events = LoadEvents::ListenTo(image);
    while (!events->Loads && html::EventLoop::Current().RunNextTask())
    {
    }
    REQUIRE(events->Loads == 1);
    auto shownBy = [](SVGImage *svgImage)
    {
      REQUIRE(svgImage);
      auto element = svgImage->RootElement()->NodeDocument().GetElementById(u8"inner");
      REQUIRE(element);
      auto *resource = Downcast<SVGImageElement>(Downcast<SVGElement>(*element)).GetCachedImage();
      REQUIRE(resource);
      CHECK(resource->HasImage());
      return resource->HasImage() ? resource->GetImage() : nullptr;
    };
    if (auto *shown = shownBy(SVGImageOf(image)))
    {
      (void)shownBy(DynamicDowncast<SVGImage>(shown));
    }
  }
}
