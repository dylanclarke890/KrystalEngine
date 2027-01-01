#include "Krystal.Web/Page/Scrolling/ScrollAnchoringController.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Animation/AnimationTestUtils.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusOptions.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include <utility>

namespace krys::web::tests
{
  namespace
  {
    /// @brief A page of twenty 50 pixel blocks (`d0` to `d19`) after an empty one (`top`), all in `w`, in the
    /// 200x100 view, with @p style.
    KRYS_NODISCARD utf8_string AnchoringPage(utf8_stringview style = {}, utf8_stringview block7 = {})
    {
      utf8_string markup = u8"<!DOCTYPE html><style>body{margin:0} #w>*{display:block;height:50px;margin:0}"
                           u8" #top{height:0}";
      markup += style;
      markup += u8"</style><div id=w><div id=top></div>";
      for (int32 i = 0; i < 20; ++i)
      {
        auto id = std::to_string(i);
        if (i == 7 && !block7.empty())
        {
          markup += block7;
          continue;
        }
        markup += u8"<div id=d";
        markup.append(id.begin(), id.end());
        markup += u8"></div>";
      }
      markup += u8"</div>";
      return markup;
    }

    KRYS_NODISCARD web::FrameView &View(AnimationPageFixture &fixture) noexcept
    {
      return *fixture.TestFrame->View();
    }

    void ScrollViewTo(AnimationPageFixture &fixture, int32 y) noexcept
    {
      View(fixture).SetScrollPosition({0, y});
      REQUIRE(ViewY(fixture) == y);
    }
  }

  TEST_CASE("ScrollAnchoringController: the view keeps its anchor where it was as layout moves it",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:scroll-adjustment]"
            "[css-scroll-anchoring:anchor-node-selection]")
  {
    SECTION("content growing above the anchor scrolls the view as far")
    {
      AnimationPageFixture fixture {AnchoringPage()};
      ScrollViewTo(fixture, 300);
      REQUIRE(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"d6"));
      fixture.SetStyle(u8"top", u8"height:120px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 420);

      // And again, from the adjusted position.
      fixture.SetStyle(u8"top", u8"height:20px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 320);
    }

    SECTION("scrolling chooses the anchor again")
    {
      AnimationPageFixture fixture {AnchoringPage()};
      ScrollViewTo(fixture, 300);
      ScrollViewTo(fixture, 500);
      CHECK(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"d10"));
      fixture.SetStyle(u8"top", u8"height:120px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 620);
    }

    SECTION("content growing below the anchor doesn't")
    {
      AnimationPageFixture fixture {AnchoringPage()};
      ScrollViewTo(fixture, 300);
      fixture.SetStyle(u8"d15", u8"height:200px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 300);
    }

    SECTION("a view at the top has no anchor")
    {
      AnimationPageFixture fixture {AnchoringPage()};
      fixture.SetStyle(u8"top", u8"height:120px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 0);
      CHECK_FALSE(View(fixture).GetScrollAnchoringController()->AnchorElement());
    }

    SECTION("an anchor that's removed is replaced")
    {
      AnimationPageFixture fixture {AnchoringPage()};
      ScrollViewTo(fixture, 300);
      fixture.ById(u8"d6").Remove();
      fixture.Frame();
      CHECK(ViewY(fixture) == 300);
      CHECK(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"d7"));
    }
  }

  TEST_CASE("ScrollAnchoringController: the anchor is the first element wholly in view",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:candidate-examination]")
  {
    SECTION("rather than its descendants")
    {
      AnimationPageFixture fixture {
        AnchoringPage({}, u8"<div id=d7><p id=p style=height:10px;margin:0></p></div>")};
      ScrollViewTo(fixture, 350);
      CHECK(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"d7"));
    }

    SECTION("that has an area")
    {
      AnimationPageFixture fixture {AnchoringPage({}, u8"<div id=d7 style=height:0></div>")};
      ScrollViewTo(fixture, 350);
      CHECK(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"d8"));
    }
  }

  TEST_CASE("ScrollAnchoringController: overflow-anchor: none excludes a subtree",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:candidate-examination]")
  {
    SECTION("on the root, the view doesn't anchor")
    {
      AnimationPageFixture fixture {AnchoringPage(u8"html{overflow-anchor:none}")};
      ScrollViewTo(fixture, 300);
      fixture.SetStyle(u8"top", u8"height:120px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 300);
    }

    SECTION("on an element, the next one is the anchor")
    {
      AnimationPageFixture fixture {AnchoringPage(u8"#d6{overflow-anchor:none}")};
      ScrollViewTo(fixture, 300);
      CHECK(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"d7"));
      fixture.SetStyle(u8"top", u8"height:120px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 420);
    }
  }

  TEST_CASE("ScrollAnchoringController: a suppression trigger on the anchor's ancestors stops the adjustment",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:suppression-triggers]")
  {
    AnimationPageFixture fixture {AnchoringPage()};
    ScrollViewTo(fixture, 300);

    SECTION("a change to their padding")
    {
      fixture.SetStyle(u8"w", u8"padding-top:120px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 300);
      // The next layout anchors again.
      fixture.SetStyle(u8"top", u8"height:10px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 310);
    }

    SECTION("but not one to an element outside the anchor's chain")
    {
      fixture.SetStyle(u8"d2", u8"height:170px");
      fixture.Frame();
      CHECK(ViewY(fixture) == 420);
    }

    SECTION("something becoming out of flow")
    {
      fixture.SetStyle(u8"d2", u8"position:absolute");
      fixture.Frame();
      CHECK(ViewY(fixture) == 300);
    }
  }

  TEST_CASE("ScrollAnchoringController: transforming the anchor differently doesn't scroll",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:suppression-triggers]")
  {
    const auto [before, after] = GENERATE(values<std::pair<const char8_t *, const char8_t *>>({
      {u8"transform:translateY(5px)", u8"transform:translateY(25px)"},
      {u8"translate:0 5px", u8"translate:0 25px"},
      {u8"rotate:10deg", u8"rotate:60deg"},
      {u8"scale:1.1", u8"scale:2"},
    }));
    const auto *id = GENERATE(u8"d6", u8"w");
    AnimationPageFixture fixture {AnchoringPage()};
    fixture.SetStyle(id, before);
    fixture.Frame();
    ScrollViewTo(fixture, 300);
    REQUIRE(View(fixture).GetScrollAnchoringController()->AnchorElement());
    fixture.SetStyle(id, after);
    // Something else has the page laid out.
    fixture.SetStyle(u8"d15", u8"height:200px");
    fixture.Frame();
    CHECK(ViewY(fixture) == 300);
  }

  TEST_CASE("ScrollAnchoringController: an anchor is only chosen once something may move",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:anchor-node-selection]")
  {
    auto &sharedSettings = Settings::Default();
    auto restoreLayout =
      MakeScopeExit([&, was = sharedSettings.UsesBoxLayout] { sharedSettings.UsesBoxLayout = was; });
    sharedSettings.UsesBoxLayout = GENERATE(false, true);
    AnimationPageFixture fixture {AnchoringPage()};
    auto *controller = View(fixture).GetScrollAnchoringController();
    // Brought up to date with this before it's scrolled.
    fixture.SetStyle(u8"top", u8"height:100px");
    (void)fixture.Document->UpdateLayout();
    ScrollViewTo(fixture, 200);
    ScrollViewTo(fixture, 300);
    fixture.Frame();
    CHECK_FALSE(controller->ChosenAnchorElement());

    SECTION("by where it was before what moves it")
    {
      fixture.SetStyle(u8"top", u8"height:180px");
      (void)fixture.Document->UpdateLayout();
      CHECK(controller->ChosenAnchorElement() == &fixture.ById(u8"d4"));
      CHECK(ViewY(fixture) == 380);
    }

    SECTION("before one's removed")
    {
      const auto removed = ShareRef(fixture.ById(u8"d4"));
      removed->Remove();
      CHECK(controller->ChosenAnchorElement() == &*removed);
      fixture.Frame();
      CHECK(ViewY(fixture) == 300);
      CHECK(controller->AnchorElement() == &fixture.ById(u8"d5"));
    }

    SECTION("as what's put in before it moves it")
    {
      auto added = fixture.Document->CreateElement(u8"div");
      REQUIRE_FALSE(added.HasException());
      auto &first = fixture.ById(u8"d0");
      REQUIRE_FALSE(first.ParentNode()->InsertBefore(*added.ReleaseValue(), &first).HasException());
      fixture.Frame();
      CHECK(ViewY(fixture) == 350);
    }
  }

  TEST_CASE("ScrollAnchoringController: a focused text control is a priority candidate",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:priority-candidates]")
  {
    AnimationPageFixture fixture {AnchoringPage({}, u8"<textarea id=t></textarea>")};
    Downcast<HTMLElement>(fixture.ById(u8"t")).Focus(html::FocusOptions {.PreventScroll = true});
    ScrollViewTo(fixture, 300);
    CHECK(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"t"));

    // The block above it grows, which moves the text control but not the first block in view.
    fixture.SetStyle(u8"d6", u8"height:80px");
    fixture.Frame();
    CHECK(ViewY(fixture) == 330);
  }

  TEST_CASE("ScrollAnchoringController: a focused element that isn't editable isn't a priority candidate",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:priority-candidates]")
  {
    AnimationPageFixture fixture {AnchoringPage({}, u8"<div id=t tabindex=0></div>")};
    Downcast<HTMLElement>(fixture.ById(u8"t")).Focus(html::FocusOptions {.PreventScroll = true});
    ScrollViewTo(fixture, 300);
    CHECK(View(fixture).GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"d6"));
  }

  TEST_CASE("ScrollAnchoringController: a scroller keeps its anchor where it was",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:scroll-adjustment]")
  {
    // This is about the render tree's own layers.
    auto &sharedSettings = Settings::Default();
    auto restoreLayout =
      MakeScopeExit([&, was = sharedSettings.UsesBoxLayout] { sharedSettings.UsesBoxLayout = was; });
    sharedSettings.UsesBoxLayout = false;
    AnimationPageFixture fixture {
      utf8_string(u8"<!DOCTYPE html><style>body{margin:0} #s{height:100px;overflow:auto}"
                  u8" #s>div{height:50px} #s>#st{height:0}</style><div id=s><div id=st></div>"
                  u8"<div></div><div></div><div id=c2></div><div></div><div></div><div></div></div>")};
    auto &scroller = fixture.ById(u8"s");
    scroller.SetScrollTop(100);
    fixture.Frame();
    REQUIRE(scroller.ScrollTop() == 100);
    auto *area = Downcast<RenderLayerModelObject>(*scroller.Renderer()).Layer()->GetScrollableArea();
    REQUIRE(area);
    REQUIRE(area->GetScrollAnchoringController());
    REQUIRE(area->GetScrollAnchoringController()->AnchorElement() == &fixture.ById(u8"c2"));

    fixture.SetStyle(u8"st", u8"height:30px");
    fixture.Frame();
    CHECK(scroller.ScrollTop() == 130);
    CHECK(ViewY(fixture) == 0);

    SECTION("but not with overflow-anchor: none")
    {
      fixture.SetStyle(u8"s", u8"overflow-anchor:none");
      fixture.Frame();
      scroller.SetScrollTop(100);
      fixture.Frame();
      fixture.SetStyle(u8"st", u8"height:0");
      fixture.Frame();
      CHECK(scroller.ScrollTop() == 100);
    }
  }

  TEST_CASE("ScrollAnchoringController: with the box layout, anchors are as the web platform tests expect",
            "[Page][Scrolling][ScrollAnchoringController][css-scroll-anchoring:anchor-node-selection]")
  {
    struct Change
    {
      const char8_t *Id;
      const char8_t *Style;
    };

    struct AnchoringTest
    {
      const char *Name;
      const char8_t *Page;

      /// @brief The scroller, or null for the page.
      const char8_t *Scroller;
      int32 From;
      List<Change> Changes;
      int32 To;
    };

    auto test = GENERATE(values<AnchoringTest>({
      {"abspos-containing-block-outside-scroller",
       u8"<style>#s{overflow:scroll;width:500px;height:400px}#space{height:1000px}#abs{position:absolute;"
       u8"width:100px;height:100px;left:25px;top:25px}#rel{position:relative;left:50px;top:100px;width:100px;"
       u8"height:75px}</style><div id=s><div id=space><div id=abs></div><div id=before></div><div "
       u8"id=rel></div></div></div>",
       u8"s",
       25,
       {{u8"before", u8"height:25px"}},
       50},
      {"abspos-containing-block-in-scroller",
       u8"<style>#s{position:relative;overflow:scroll;width:500px;height:400px}#space{height:1000px}#abs{"
       u8"position:absolute;width:100px;height:100px;left:25px;top:25px}#rel{position:relative;left:50px;top:"
       u8"100px;width:100px;height:75px}</style><div id=s><div id=space><div id=abs></div><div "
       u8"id=before></div><div id=rel></div></div></div>",
       u8"s",
       25,
       {{u8"before", u8"height:25px"}},
       25},
      {"abspos-contributes-to-static-parent-bounds",
       u8"<style>body,html,#static{height:0}#abs{position:absolute;left:50px;top:50px;height:1200px;padding:"
       u8"50px;border:5px solid gray}#anchor{width:100px;height:100px}</style><div id=static><div "
       u8"id=abs><div id=changer></div><div id=anchor></div></div></div>",
       nullptr,
       120,
       {{u8"changer", u8"height:100px"}},
       220},
      {"contain-paint-offscreen-container",
       u8"<style>body{height:10000px}#container{contain:paint}#overflow{position:relative;top:300px;height:"
       u8"10px}#anchor{width:10px;height:50px}</style><div style='height:800px'></div><div id=container "
       u8"style='height:40px'><div id=overflow></div></div><div id=changer style='height:150px'></div><div "
       u8"id=anchor></div>",
       nullptr,
       1'000,
       {{u8"changer", u8"height:50px"}},
       900},
      {"descend-into-container-with-float",
       u8"<style>body{height:4000px}#outer{width:300px}#outer:after{content:' "
       u8"';clear:both;display:table}#float{float:left;height:500px;width:100%}#inner{height:100px}</"
       u8"style><div id=outer><div id=zeroheight><div id=float><div id=changer></div><div "
       u8"id=inner></div></div></div></div><div>after</div>",
       nullptr,
       50,
       {{u8"changer", u8"height:50px"}},
       100},
      {"descend-into-container-with-overflow",
       u8"<style>body{height:4000px}#outer{width:300px}#zeroheight{height:0}#changer{height:100px}#bottom{"
       u8"margin-top:600px}</style><div id=outer><div id=zeroheight><div id=changer></div><div "
       u8"id=bottom>bottom</div></div></div>",
       nullptr,
       200,
       {{u8"changer", u8"height:200px"}},
       300},
      {"exclude-fixed-position",
       u8"<style>body{height:4000px;margin:0}#fixed,#content{width:200px;height:100px}#fixed{position:fixed;"
       u8"left:100px;top:50px}#before{height:50px}#content{margin-top:100px}</style><div "
       u8"id=fixed>fixed</div><div id=before></div><div id=content>content</div>",
       nullptr,
       100,
       {{u8"before", u8"height:100px"}},
       150},
      {"image-001",
       u8"<style>body{height:4000px}#spacer{height:100px}img{width:500px;height:500px}</style><div "
       u8"id=spacer></div><br><br><img>",
       nullptr,
       150,
       {{u8"spacer", u8"height:150px"}},
       200},
      {"inline-block",
       u8"<style>body{height:4000px}#outer{line-height:100px}#ib1,#ib2{display:inline-block}</style><span "
       u8"id=outer><span id=ib1>abc</span><br><br><span id=ib2>def</span></span>",
       nullptr,
       150,
       {{u8"ib1", u8"line-height:150px"}},
       200},
      {"inline-block-002",
       u8"<style>body{height:4000px}#ib1,#ib2{display:inline-block;height:100px;width:100%}</style><span "
       u8"id=ib1></span><br><br><span id=ib2></span>",
       nullptr,
       150,
       {{u8"ib1", u8"height:150px"}},
       200},
      {"negative-layout-overflow",
       u8"<style>body{height:1200px}#header{position:relative;height:100px}#evil{position:relative;top:-"
       u8"900px;height:1000px;width:100px}#changer{height:100px}#anchor{height:100px}</style><div "
       u8"id=header><div id=evil></div></div><div id=changer></div><div id=anchor></div>",
       nullptr,
       250,
       {{u8"changer", u8"height:200px"}},
       350},
      {"opt-out-table",
       u8"<style>#s{height:200px;overflow:scroll}#before{height:50px}#table{display:table;overflow-anchor:"
       u8"none;width:100px;height:100px;margin-bottom:500px}</style><div id=s><div id=before></div><div "
       u8"id=table>content</div></div>",
       u8"s",
       50,
       {{u8"before", u8"height:100px"}},
       50},
      {"opt-out-inner-table",
       u8"<style>#s{height:200px;overflow:scroll}#before{height:50px}#row{display:table-row;overflow-anchor:"
       u8"none;width:100px;height:100px}#after{margin-bottom:500px}</style><div id=s><div "
       u8"id=before></div><div id=row>content</div><div id=after></div></div>",
       u8"s",
       50,
       {{u8"before", u8"height:100px"}},
       50},
      {"scroll-padding-affects-anchoring",
       u8"<style>#s{overflow:auto;height:500px;scroll-padding-top:200px}#changer{height:100px}#content{"
       u8"height:1000px}</style><div id=s><div id=changer></div><div id=content></div></div>",
       u8"s",
       50,
       {{u8"changer", u8"height:200px"}},
       150},
      {"subtree-exclusion",
       u8"<style>body{height:4000px}#a,#b{width:100px}#b{height:100px}#inner{width:100px;height:100px}#a{"
       u8"overflow-anchor:none}</style><div id=changer1></div><div id=a><div id=inner></div><div "
       u8"id=changer2></div></div><div id=b></div>",
       nullptr,
       50,
       {{u8"changer1", u8"height:100px"}, {u8"changer2", u8"height:50px"}},
       200},
      {"a transformed scroller",
       u8"<style>#s{overflow:scroll;height:200px;transform:translate(20px,30px)}#content{height:100px;margin-"
       u8"bottom:900px}</style><div id=s><div id=changer></div><div style='height:80px'></div><div "
       u8"id=content></div></div>",
       u8"s",
       60,
       {{u8"changer", u8"height:70px"}},
       130},
    }));
    INFO(test.Name);
    AnimationPageFixture fixture {u8"<!DOCTYPE html>" + utf8_string(test.Page)};
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    View(fixture).Resize({800, 600});
    (void)fixture.Document->UpdateLayout();
    auto &scroller = test.Scroller ? fixture.ById(test.Scroller) : *fixture.Document->ScrollingElement();
    scroller.SetScrollTop(test.From);
    REQUIRE(scroller.ScrollTop() == test.From);
    for (const auto &change : test.Changes)
    {
      fixture.SetStyle(change.Id, change.Style);
    }
    (void)fixture.Document->UpdateLayout();
    CHECK(scroller.ScrollTop() == test.To);
  }
}
