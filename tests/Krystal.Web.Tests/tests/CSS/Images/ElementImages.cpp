#include "Krystal.Web/CSS/Images/ElementImages.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Image.Tests/AnimatedImages.hpp"
#include "Krystal.Image.Tests/TestImages.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Graphics/Images/BitmapImage.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::tests
{
  namespace
  {
    using namespace std::chrono_literals;

    /// @brief A page that's laid out with boxes, whose images tell the render tree nothing.
    struct BoxImagesPage
    {
      LoaderFixture Loader;
      bool WasUsingBoxLayout {std::exchange(Settings::Default().UsesBoxLayout, true)};
      UniquePtr<PageInFrameFixture> Page;
      List<Pair<CachedResourceHandle<CachedImage>, CachedImageClient *>> Unlistened;

      explicit BoxImagesPage(bool defersLoads) noexcept
      {
        Loader.Strategy.Resources[u8"file:///a.gif"] = img::tests::images::AnimatedGIF;
        Loader.Strategy.Resources[u8"file:///a.png"] = img::tests::images::PNG;
        Loader.Strategy.Defer = defersLoads;
      }

      ~BoxImagesPage() noexcept
      {
        ListenAgain();
        Page = nullptr;
        Settings::Default().UsesBoxLayout = WasUsingBoxLayout;
      }

      /// @brief Tells the renderers again, which stop listening as they go away.
      void ListenAgain() noexcept
      {
        for (auto &[image, client] : std::exchange(Unlistened, {}))
        {
          image->AddClient(*client);
        }
      }

      void Open(utf8_string markup) noexcept
      {
        Page = CreateUnique<PageInFrameFixture>(krys::move(markup));
        if (!Loader.Strategy.Defer)
        {
          RunNetworkingTasks();
        }
        (void)Page->PaintedFromBoxes();
        for (const auto *url : {u8"file:///a.gif", u8"file:///a.png"})
        {
          auto *image = DynamicDowncast<CachedImage>(
            Page->Document->GetCachedResourceLoader().GetCachedResource(net::Url(url)));
          for (auto *renderer = static_cast<RenderObject *>(Page->Document->GetRenderView());
               image && renderer; renderer = renderer->NextInPreOrder())
          {
            if (auto &client = renderer->GetCachedImageClient(); image->HasClient(client))
            {
              image->RemoveClient(client);
              Unlistened.emplace_back(image, &client);
            }
          }
        }
        REQUIRE_FALSE(Unlistened.empty());
        REQUIRE(Page->Document->LayoutMarks().empty());
      }

      KRYS_NODISCARD BitmapImage &Gif() noexcept
      {
        auto *image =
          Page->Document->GetCachedResourceLoader().GetCachedResource(net::Url(u8"file:///a.gif"));
        return Downcast<BitmapImage>(*Downcast<CachedImage>(*image).GetImage());
      }

      KRYS_NODISCARD bool IsMarked(DOMStringView id, dom::LayoutMark mark) noexcept
      {
        return Page->ById(id).LayoutMarks().contains(mark);
      }
    };
  }

  TEST_CASE("ElementImages: a box is laid out or painted again once an image in its style loads",
            "[CSS][Images][ElementImages]")
  {
    BoxImagesPage page(true);
    page.Open(u8"<style>#before::before { content: url(file:///a.png) } #letter::first-letter { background: "
              u8"url(file:///a.png) } #marker::marker { content: url(file:///a.png) }</style>"
              u8"<div id=background style='background: url(file:///a.png)'>a</div>"
              u8"<div id=border style='border: 2px solid; border-image: url(file:///a.png) 1'>a</div>"
              u8"<div id=mask style='mask: url(file:///a.png)'>a</div>"
              u8"<div id=shape style='float: left; shape-outside: url(file:///a.png)'>a</div>"
              u8"<ul style='list-style-image: url(file:///a.png)'><li id=item>a</ul>"
              u8"<ul><li id=marker>a</ul><div id=before>a</div><div id=letter>abc</div>"
              u8"<div id=mixed style='background: cross-fade(url(file:///a.png), url(file:///a.gif) 50%)'>a"
              u8"</div><img id=img src='file:///a.png'><div id=none>a</div>");
    page.Loader.Strategy.CompleteDeferred();
    RunNetworkingTasks();

    for (const auto *id : {u8"background", u8"border", u8"mask", u8"letter", u8"mixed"})
    {
      CAPTURE(std::string(id, id + std::char_traits<char8_t>::length(id)));
      CHECK(page.IsMarked(id, dom::LayoutMark::NeedsRepaint));
      CHECK_FALSE(page.IsMarked(id, dom::LayoutMark::NeedsBoxes));
    }
    for (const auto *id : {u8"shape", u8"item", u8"img"})
    {
      CAPTURE(std::string(id, id + std::char_traits<char8_t>::length(id)));
      CHECK(page.IsMarked(id, dom::LayoutMark::NeedsBoxes));
    }
    CHECK_FALSE(page.Page->ById(u8"before").LayoutMarks().empty());
    CHECK(page.Page->ById(u8"none").LayoutMarks().empty());

    (void)page.Page->PaintedFromBoxes();
    CHECK(page.Page->ById(u8"img").GetBoundingClientRect()->Width() > 0);
  }

  TEST_CASE("ElementImages: an animated image's frames repaint its box, unless it's out of view",
            "[CSS][Images][ElementImages]")
  {
    BoxImagesPage page(false);
    const auto show = [&](utf8_stringview shown)
    {
      page.Open(u8"<style>body { margin: 0 } #in { display: block; width: 9px; height: 9px }</style>"
                u8"<div id=box style='height: 60px; overflow: auto'>"
                + utf8_string(shown) + u8"<div style='height: 1000px'></div></div>");
    };
    SECTION("An img")
    {
      show(u8"<img id=in src='file:///a.gif'>");
    }
    SECTION("A background")
    {
      show(u8"<div id=in style='background: url(file:///a.gif)'></div>");
    }
    SECTION("A marker outside its item")
    {
      show(u8"<li id=in style='display: list-item; margin-left: 40px; list-style-image: url(file:///a.gif)'>"
           u8"</li>");
    }

    auto &loop = html::EventLoop::Current();
    auto &view = *page.Page->Frame->View();
    auto &image = page.Gif();
    const auto start = loop.Now();
    REQUIRE(image.IsAnimating());
    loop.Run(start + 100ms);
    CHECK(image.CurrentFrameIndex() == 1u);
    CHECK(page.IsMarked(u8"in", dom::LayoutMark::NeedsRepaint));
    CHECK_FALSE(page.IsMarked(u8"in", dom::LayoutMark::NeedsBoxes));
    (void)page.Page->PaintedFromBoxes();
    CHECK(image.IsAnimating());

    // Out of view, its next frame is its last.
    page.Page->ById(u8"box").ScrollTo(0, 500);
    (void)page.Page->PaintedFromBoxes();
    loop.Run(start + 200ms);
    REQUIRE(view.ExistingPausedImages());
    CHECK(view.ExistingPausedImages()->Contains(page.Page->ById(u8"in")));
    CHECK_FALSE(page.IsMarked(u8"in", dom::LayoutMark::NeedsRepaint));
    (void)page.Page->PaintedFromBoxes();
    CHECK_FALSE(image.IsAnimating());

    // Back in view, it goes on.
    page.Page->ById(u8"box").ScrollTo(0, 0);
    (void)page.Page->PaintedFromBoxes();
    view.ResumeVisibleImageAnimations();
    CHECK_FALSE(view.ExistingPausedImages()->Contains(page.Page->ById(u8"in")));
    CHECK(image.IsAnimating());

    // Its element no longer has it.
    page.Page->ById(u8"box").ScrollTo(0, 500);
    (void)page.Page->PaintedFromBoxes();
    loop.Run(start + 400ms);
    CHECK(view.ExistingPausedImages()->Contains(page.Page->ById(u8"in")));
    page.ListenAgain();
    REQUIRE_FALSE(page.Page->ById(u8"in").SetAttribute(u8"style", u8"display: none").HasException());
    page.Page->ById(u8"in").RemoveAttribute(u8"src");
    (void)page.Page->Document->UpdateLayout();
    CHECK_FALSE(view.ExistingPausedImages()->Contains(page.Page->ById(u8"in")));
  }
}
