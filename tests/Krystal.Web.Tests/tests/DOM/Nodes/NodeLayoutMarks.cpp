#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "Krystal.Web/DOM/Types/LayoutMark.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"

namespace krys::web
{
  namespace
  {
    using enum dom::LayoutMark;

    /// @brief A page laid out from its boxes, with nothing marked.
    struct MarksFixture
    {
      tests::PageInFrameFixture Page;
      bool WasUsingBoxLayout;

      explicit MarksFixture(utf8_string markup)
          : Page(krys::move(markup)), WasUsingBoxLayout(Page.Document->GetSettings().UsesBoxLayout)
      {
        Page.Document->GetSettings().UsesBoxLayout = true;
        LayOut();
        REQUIRE(Page.Document->LayoutMarks().empty());
      }

      ~MarksFixture()
      {
        Page.Document->GetSettings().UsesBoxLayout = WasUsingBoxLayout;
      }

      void LayOut()
      {
        (void)Page.Document->UpdateLayout();
        REQUIRE(Page.Document->View()->Placement());
      }

      KRYS_NODISCARD Element &Get(const char8_t *id)
      {
        auto element = Page.Document->GetElementById(id);
        REQUIRE(element);
        return *element;
      }

      /// @brief Sets the style of the element @p id, and has styles resolved but nothing laid out.
      void Style(const char8_t *id, const char8_t *style)
      {
        REQUIRE_FALSE(Get(id).SetAttribute(u8"style", style).HasException());
        (void)Page.Document->UpdateStyleIfNeeded();
      }
    };
  }

  TEST_CASE("Node: a change marks it with what it asks of layout", "[DOM][Node]")
  {
    MarksFixture fixture(u8"<div id=around><p id=a>Text</p></div><p id=b>More</p>");
    auto &element = fixture.Get(u8"a");

    fixture.Style(u8"a", u8"color: red");
    CHECK(element.LayoutMarks() == dom::LayoutMarks {NeedsRepaint});

    fixture.Style(u8"a", u8"color: red; width: 50px");
    CHECK(element.LayoutMarks() == dom::LayoutMarks {NeedsRepaint, NeedsLayout});

    fixture.LayOut();
    fixture.Style(u8"a", u8"color: red; width: 50px; transform: translateX(5px)");
    CHECK(element.LayoutMarks() == dom::LayoutMarks {NeedsRepaint});
    fixture.LayOut();
    fixture.Style(u8"a", u8"color: red; width: 50px");
    CHECK(element.LayoutMarks() == dom::LayoutMarks {NeedsRepaint});

    fixture.Style(u8"a", u8"display: inline");
    CHECK(element.LayoutMarks().contains(NeedsBoxes));

    // What it's in knows, and nothing else.
    CHECK(fixture.Get(u8"around").LayoutMarks() == dom::LayoutMarks {DescendantChanged});
    CHECK(fixture.Page.Document->LayoutMarks().contains(DescendantChanged));
    CHECK(fixture.Get(u8"b").LayoutMarks().empty());

    // Laying the page out takes the marks off.
    fixture.LayOut();
    CHECK(element.LayoutMarks().empty());
    CHECK(fixture.Get(u8"around").LayoutMarks().empty());
    CHECK(fixture.Page.Document->LayoutMarks().empty());
  }

  TEST_CASE("Node: what its boxes tell, or its pseudo-elements', marks it too", "[DOM][Node]")
  {
    MarksFixture fixture(u8"<style>#b::before { content: 'x' } #b.wide::before { padding: 5px }</style>"
                         u8"<p id=a>Text</p><p id=b>More</p>");
    // It isn't drawn differently, but what's under the mouse is asked for its cursor.
    fixture.Style(u8"a", u8"cursor: wait");
    CHECK_FALSE(fixture.Get(u8"a").LayoutMarks().empty());

    REQUIRE_FALSE(fixture.Get(u8"b").SetAttribute(u8"class", u8"wide").HasException());
    (void)fixture.Page.Document->UpdateStyleIfNeeded();
    CHECK(fixture.Get(u8"b").LayoutMarks() == dom::LayoutMarks {NeedsLayout});

    // They inherit its colour.
    fixture.LayOut();
    fixture.Style(u8"b", u8"color: red");
    CHECK(fixture.Get(u8"b").LayoutMarks() == dom::LayoutMarks {NeedsRepaint});
  }

  TEST_CASE("Node: what fades or is stacked elsewhere isn't laid out", "[DOM][Node]")
  {
    MarksFixture fixture(u8"<p id=a>Text</p>");
    fixture.Style(u8"a", u8"opacity: .5");
    CHECK(fixture.Get(u8"a").LayoutMarks() == dom::LayoutMarks {NeedsRepaint});
    fixture.LayOut();
    fixture.Style(u8"a", u8"");
    CHECK(fixture.Get(u8"a").LayoutMarks() == dom::LayoutMarks {NeedsRepaint});
    fixture.LayOut();
    fixture.Style(u8"a", u8"opacity: .5; padding: 3px");
    CHECK(fixture.Get(u8"a").LayoutMarks().contains(NeedsLayout));

    fixture.Style(u8"a", u8"position: relative");
    fixture.LayOut();
    fixture.Style(u8"a", u8"position: relative; z-index: 1");
    CHECK(fixture.Get(u8"a").LayoutMarks() == dom::LayoutMarks {NeedsRepaint});
  }

  TEST_CASE("Node: a select is only marked with what changes in it", "[DOM][Node]")
  {
    MarksFixture fixture(u8"<div id=around><select id=menu style='color: inherit'><option>One</select>"
                         u8"<select id=list size=2 style='color: inherit'><option>One</select></div>");
    fixture.Style(u8"around", u8"color: red");
    for (const auto *id : {u8"menu", u8"list"})
    {
      CHECK(fixture.Get(id).LayoutMarks().contains(NeedsRepaint));
      CHECK_FALSE(fixture.Get(id).LayoutMarks().contains(NeedsLayout));
      CHECK_FALSE(fixture.Get(id).LayoutMarks().contains(NeedsBoxes));
    }

    fixture.LayOut();
    auto added = fixture.Page.Document->CreateElement(u8"option").ReleaseValue();
    REQUIRE_FALSE(fixture.Get(u8"menu").AppendChild(*added).HasException());
    CHECK(fixture.Get(u8"menu").LayoutMarks().contains(NeedsBoxes));
  }

  TEST_CASE("Node: text and what comes and goes need new boxes", "[DOM][Node]")
  {
    MarksFixture fixture(u8"<div id=around><p id=a>Text</p></div>");

    SECTION("text")
    {
      auto *text = fixture.Get(u8"a").FirstChild();
      REQUIRE(text);
      Downcast<Text>(*text).Data(u8"Other text");
      (void)fixture.Page.Document->UpdateStyleIfNeeded();
      CHECK(text->LayoutMarks().contains(NeedsBoxes));
    }
    SECTION("an element put in")
    {
      auto added = fixture.Page.Document->CreateElement(u8"p").ReleaseValue();
      REQUIRE_FALSE(fixture.Get(u8"around").AppendChild(*added).HasException());
      (void)fixture.Page.Document->UpdateStyleIfNeeded();
      CHECK(added->LayoutMarks().contains(NeedsBoxes));
    }
    SECTION("an element taken out")
    {
      fixture.Get(u8"a").Remove();
      CHECK(fixture.Get(u8"around").LayoutMarks().contains(NeedsBoxes));
    }
    CHECK(fixture.Get(u8"around").LayoutMarks().contains(DescendantChanged));
  }

  TEST_CASE("Node: what's drawn differently is marked, whether or not it has a renderer", "[DOM][Node]")
  {
    using namespace std::chrono_literals;
    auto &settings = Settings::Default();
    auto restore = MakeScopeExit([&settings, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    tests::PageInFrameFixture page(
      u8"<style>body { margin: 0 } ::highlight(mark) { background: gold }</style><div id=box style='height: "
      u8"60px; overflow: auto'><progress id=bar></progress><canvas id=canvas width=20 height=9></canvas><p "
      u8"id=text>some text</p><svg id=svg width=20 height=20><filter id=filter><feDiffuseLighting id=lit>"
      u8"<feDistantLight id=light azimuth=3 /></feDiffuseLighting></filter><rect width=9 height=9 "
      u8"filter=url(#filter) /></svg><div style='height: 900px'></div></div>",
      {300, 200});
    auto &document = *page.Document;
    auto &canvas = Downcast<HTMLCanvasElement>(Downcast<HTMLElement>(page.ById(u8"canvas")));
    REQUIRE(canvas.GetContext(u8"2d"));
    (void)page.PaintedFromBoxes();
    document.ClearLayoutMarks();
    const auto isMarked = [&](DOMStringView id, dom::LayoutMark mark)
    {
      return page.ById(id).LayoutMarks().contains(mark);
    };

    SECTION("An indeterminate progress bar's next frame, while it's painted")
    {
      auto &loop = html::EventLoop::Current();
      auto &frame = *page.Frame;
      auto now = loop.Now();
      // Whether it has another frame, within a few of the host's.
      const auto moves = [&]
      {
        (void)page.PaintedFromBoxes();
        frame.UpdateRendering();
        REQUIRE_FALSE(frame.IsRenderingUpdateScheduled());
        REQUIRE(document.LayoutMarks().empty());
        now += 60ms;
        loop.Run(now);
        // The renderer goes on scheduling updates, in view or not.
        const auto isMoving = isMarked(u8"bar", dom::LayoutMark::NeedsRepaint);
        CHECK((!isMoving || frame.IsRenderingUpdateScheduled()));
        return isMoving;
      };
      CHECK(moves());
      CHECK(moves());
      // It isn't in view, where it isn't painted again.
      page.ById(u8"box").ScrollTo(0, 500);
      (void)moves();
      CHECK_FALSE(moves());
      page.ById(u8"box").ScrollTo(0, 0);
      CHECK(moves());
      // With a value it doesn't move.
      (void)page.ById(u8"bar").SetAttribute(u8"value", u8"0.5");
      CHECK(isMarked(u8"bar", dom::LayoutMark::NeedsRepaint));
      (void)moves();
      CHECK_FALSE(moves());
    }

    SECTION("What a custom highlight is over")
    {
      auto &text = *page.ById(u8"text").FirstChild();
      auto range = document.CreateRange();
      REQUIRE_FALSE(range->SetStart(text, 1).HasException());
      REQUIRE_FALSE(range->SetEnd(text, 6).HasException());
      auto &frame = *page.Frame;
      frame.UpdateRendering();
      REQUIRE_FALSE(frame.IsRenderingUpdateScheduled());
      document.GetHighlightRegistry().Set(u8"mark", Highlight::Create({Ref<dom::AbstractRange>(range)}));
      CHECK(frame.IsRenderingUpdateScheduled());
      frame.UpdateRendering();
      // It isn't painted again until it changes.
      CHECK(document.LayoutMarks().empty());
      REQUIRE_FALSE(frame.IsRenderingUpdateScheduled());
      document.GetHighlightRegistry().Clear();
      CHECK(frame.IsRenderingUpdateScheduled());
    }

    SECTION("A canvas that's reset")
    {
      canvas.Width(20);
      CHECK_FALSE(isMarked(u8"canvas", dom::LayoutMark::NeedsBoxes));
      canvas.Width(30);
      CHECK(isMarked(u8"canvas", dom::LayoutMark::NeedsBoxes));
    }

    SECTION("A filter's light")
    {
      (void)page.ById(u8"light").SetAttribute(u8"azimuth", u8"60");
      CHECK(isMarked(u8"lit", dom::LayoutMark::NeedsLayout));
    }
  }
}
