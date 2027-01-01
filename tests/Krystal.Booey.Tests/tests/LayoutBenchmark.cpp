#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Booey/View.hpp"
#include "Krystal.Gfx.Tests/Golden.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include <algorithm>
#include <chrono>
#include <format>
#include <map>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace krys::boo::tests
{
  using namespace gfx::tests;

  namespace
  {
    /// @brief The median milliseconds that @p run takes, of nine runs after a first that isn't counted.
    /// @param prepare Runs before each, untimed.
    template <typename TRun, typename TPrepare>
    KRYS_NODISCARD double MedianCost(const TRun &run, const TPrepare &prepare)
    {
      using namespace std::chrono;
      std::vector<double> costs;
      for (auto pass = 0; pass < 10; ++pass)
      {
        prepare(pass);
        const auto start = steady_clock::now();
        run();
        const auto cost = duration<double, std::milli>(steady_clock::now() - start).count();
        if (pass)
        {
          costs.push_back(cost);
        }
      }
      std::ranges::sort(costs);
      return costs[costs.size() / 2];
    }

    KRYS_NODISCARD utf8_string Repeated(int32 count, const auto &make)
    {
      utf8_string html;
      for (auto index = 0; index < count; ++index)
      {
        html += make(index, index == count / 2 ? utf8_string(u8" id=changed") : utf8_string());
      }
      return html;
    }

    /// @brief Reports how long the page @p body takes to build boxes for, lay out and paint from its box
    /// layout, and how long the render tree takes after its element with the id `changed` changes.
    void ReportLayoutCosts(const std::string &name, const utf8_string &body)
    {
      static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
      (void)fonts;
      View view({1'280, 800});
      view.LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' }</style>" + body);
      WaitForCommit(view);
      WaitForLoad(view);
      auto &document = view.Document();
      // The render tree's costs are its own.
      document.GetSettings().UsesBoxLayout = false;
      (void)document.UpdateLayout();
      auto changed = document.GetElementById(u8"changed");
      REQUIRE(changed);

      const auto nothing = [](int32) {};
      auto size = web::LayoutSize(1'280, 800);
      const auto boxes = MedianCost([&] { (void)web::layout::BoxTree::Build(document); }, nothing);
      // Boxes are laid out from scratch once, so each run has its own.
      auto tree = UniquePtr<web::layout::BoxTree> {};
      auto build = [&](int32)
      {
        tree = CreateUnique<web::layout::BoxTree>(web::layout::BoxTree::Build(document));
      };
      const auto layout = MedianCost([&] { (void)web::layout::LayoutBoxTree(*tree, size); }, build);
      // Laid out again by what laid it out before, which has its text's measurements.
      build(0);
      auto keeper = CreateUnique<web::layout::BoxLayout>(*tree, tree->Root());
      (void)keeper->Layout(tree->Root(), size, size);
      const auto measured = MedianCost([&] { (void)keeper->Layout(tree->Root(), size, size); }, nothing);

      // Scripts change it to and fro.
      const auto change = [&](utf8_stringview property, utf8_stringview one, utf8_stringview other)
      {
        return MedianCost([&] { (void)document.UpdateLayout(); },
                          [&](int32 pass)
                          {
                            auto style = utf8_string(property) + u8":" + utf8_string(pass % 2 ? one : other);
                            (void)changed->SetAttribute(u8"style", style);
                          });
      };
      // The boxes again after a change to it, taking those of what's unchanged.
      keeper = nullptr;
      build(0);
      document.ClearLayoutMarks();
      const auto rebuilt = MedianCost(
        [&]
        {
          tree = CreateUnique<web::layout::BoxTree>(web::layout::BoxTree::Build(document, krys::move(tree)));
        },
        [&](int32 pass)
        {
          document.ClearLayoutMarks();
          (void)changed->SetAttribute(u8"style", pass % 2 ? u8"padding-bottom:5px" : u8"padding-bottom:9px");
          (void)document.UpdateLayout();
        });
      const auto laidOutAgain = MedianCost(
        [&] { (void)web::layout::LayoutBoxTree(*tree, size); },
        [&](int32 pass)
        {
          document.ClearLayoutMarks();
          (void)changed->SetAttribute(u8"style", pass % 2 ? u8"padding-bottom:5px" : u8"padding-bottom:9px");
          (void)document.UpdateLayout();
          tree = CreateUnique<web::layout::BoxTree>(web::layout::BoxTree::Build(document, krys::move(tree)));
        });
      const auto oldColour = change(u8"color", u8"red", u8"blue");
      const auto oldHeight = change(u8"padding-bottom", u8"5px", u8"9px");
      // Everything in the page is laid out again in a body of another width.
      const auto oldWhole = MedianCost(
        [&] { (void)document.UpdateLayout(); }, [&](int32 pass)
        { (void)document.Body()->SetAttribute(u8"style", pass % 2 ? u8"width:1000px" : u8"width:1100px"); });

      // Its renderers are made and laid out from nothing, once the page is styled.
      const auto hide = [&](int32)
      {
        (void)document.Body()->SetAttribute(u8"style", u8"display:none");
        (void)document.UpdateLayout();
        (void)document.Body()->SetAttribute(u8"style", u8"");
      };
      const auto oldStylesAndRenderers = MedianCost([&] { (void)document.UpdateStyleIfNeeded(); }, hide);
      const auto oldFirst = MedianCost([&] { (void)document.UpdateLayout(); }, hide);

      auto &frameView = *view.Frame().View();
      document.GetSettings().UsesBoxLayout = true;
      (void)document.UpdateLayout();
      (void)frameView.Placement();
      const auto painted = MedianCost(
        [&]
        {
          web::DisplayListRecorder recorder(SizeF(1'280, 800));
          frameView.PaintFragments(recorder, 1.f);
          (void)recorder.TakeDisplayList();
        },
        nothing);
      // What a script changes, up to where everything is again, the render tree's part included.
      const auto updated = [&](utf8_stringview property, utf8_stringview one, utf8_stringview other)
      {
        return MedianCost(
          [&]
          {
            (void)document.UpdateLayout();
            // Fragments are placed as they're asked for.
            (void)frameView.Placement()->FragmentsOf(*changed);
          },
          [&](int32 pass)
          {
            auto style = utf8_string(property) + u8":" + utf8_string(pass % 2 ? one : other);
            (void)changed->SetAttribute(u8"style", style);
          });
      };
      const auto newColour = updated(u8"color", u8"red", u8"blue");
      const auto newHeight = updated(u8"padding-bottom", u8"5px", u8"9px");
      document.GetSettings().UsesBoxLayout = false;
      // The render tree's layers paint themselves, so its painting isn't measured.
      WARN(std::format("{}: box layout: boxes {:.2f}, after a change {:.2f}, layout {:.2f}, after a change "
                       "{:.2f}, with text "
                       "measured {:.2f}, painting {:.2f}, a colour {:.2f}, a height {:.2f}. "
                       "Render tree: layout {:.2f}, a colour {:.2f}, a height {:.2f}, styles and renderers "
                       "{:.2f}, those and a first layout {:.2f}.",
                       name, boxes, rebuilt, layout, laidOutAgain, measured, painted, newColour, newHeight,
                       oldWhole, oldColour, oldHeight, oldStylesAndRenderers, oldFirst));
    }
  }

  // Hidden: run it on its own (`[.layout-benchmark]`), in Release.
  namespace
  {
    /// @brief Reports what each part of bringing the page @p body up to date takes after a change to its
    /// element with the id `changed`: to a colour, and to its height.
    void ReportChangeCosts(const std::string &name, const utf8_string &body)
    {
      static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
      (void)fonts;
      View view({1'280, 800});
      view.LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' }</style>" + body);
      WaitForCommit(view);
      WaitForLoad(view);
      auto &document = view.Document();
      document.GetSettings().UsesBoxLayout = false;
      (void)document.UpdateLayout();
      auto changed = document.GetElementById(u8"changed");
      REQUIRE(changed);
      const auto size = web::LayoutSize(1'280, 800);

      using Clock = std::chrono::steady_clock;
      std::map<std::string, std::vector<double>> costs;
      auto time = [&](const char *part, const auto &run)
      {
        const auto start = Clock::now();
        run();
        costs[part].push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
      };
      auto tree = CreateUnique<web::layout::BoxTree>(web::layout::BoxTree::Build(document));
      auto root = web::layout::LayoutBoxTree(*tree, size);
      web::painting::RecordPaintedBounds(root);
      tree->KeepFragments(root);
      UniquePtr<web::painting::FragmentPlacement> placement;
      for (auto pass = 0; pass < 12; ++pass)
      {
        document.ClearLayoutMarks();
        (void)changed->SetAttribute(u8"style", pass % 2 ? u8"color:red" : u8"color:blue");
        time("1 colour: styles and render tree", [&] { (void)document.UpdateLayout(); });
        List<web::Element *> elements {changed.get()};
        auto restyled = web::layout::RestyledBoxes {};
        time("2 colour: restyle its boxes", [&] { (void)tree->Restyle(elements, &restyled); });
        time("3 colour: painted bounds", [&] { web::painting::RecordPaintedBounds(root, restyled.Boxes); });
        time("4 height: drop the placement", [&] { placement = nullptr; });
        time("5 height: placement",
             [&]
             {
               placement = CreateUnique<web::painting::FragmentPlacement>(
                 *tree, root, web::painting::FragmentScrollStates {});
             });
        document.ClearLayoutMarks();
        (void)changed->SetAttribute(u8"style", pass % 2 ? u8"padding-bottom:5px" : u8"padding-bottom:9px");
        (void)document.UpdateLayout();
        placement = nullptr;
        tree->SetLastFragments(krys::move(root));
        time("5 height: boxes",
             [&]
             {
               tree =
                 CreateUnique<web::layout::BoxTree>(web::layout::BoxTree::Build(document, krys::move(tree)));
             });
        time("6 height: layout", [&] { root = web::layout::LayoutBoxTree(*tree, size); });
        time("7 height: painted bounds", [&] { web::painting::RecordPaintedBounds(root); });
        time("8 height: keep the fragments", [&] { tree->KeepFragments(root); });
        time("9 height: take the marks off", [&] { document.ClearLayoutMarks(); });
      }
      placement = nullptr;
      std::string report = name + ":";
      for (auto &[part, times] : costs)
      {
        std::ranges::sort(times);
        report += std::format("\n  {} {:.2f}", part, times[times.size() / 2]);
      }
      WARN(report);
    }

    void ForEachBenchmarkPage(const auto &report)
    {
      const auto sentence = utf8_string(u8"The quick brown fox jumps over the <b>lazy</b> dog, and then <a "
                                        u8"href=#>walks</a> all the way home. ");
      // What painting takes shouldn't grow with what's off screen.
      for (auto count : {10, 1'000})
      {
        report(
          std::format("article, {} paragraphs", count),
          Repeated(count, [&](int32, const utf8_string &id)
                   { return u8"<p" + id + u8">" + sentence + sentence + sentence + sentence + u8"</p>"; }));
      }
      // What comes after a list has its counter around it.
      report("list, then 1000 paragraphs",
             u8"<ul><li>One<li>Two</ul>"
               + Repeated(1'000, [&](int32, const utf8_string &id)
                          { return u8"<p" + id + u8">" + sentence + sentence + u8"</p>"; }));
      report(
        "grid of 1000 cards",
        u8"<style>.g { display: grid; grid-template-columns: repeat(5, 1fr); gap: 8px } .c { display: flex; "
        u8"flex-direction: column; border: 1px solid; padding: 8px }</style><div class=g>"
          + Repeated(1'000,
                     [&](int32, const utf8_string &id)
                     {
                       return u8"<div class=c" + id + u8"><h3>Card</h3><p>" + sentence
                              + u8"</p><button>Open</button></div>";
                     })
          + u8"</div>");
      report("fixed bar, 1000 paragraphs",
             u8"<div style='position: fixed; left: 0; top: 0; width: 100%; height: 40px; background: "
             u8"teal'>A bar</div>"
               + Repeated(1'000, [&](int32, const utf8_string &id)
                          { return u8"<p" + id + u8">" + sentence + sentence + u8"</p>"; }));
      report("open modal, 1000 paragraphs",
             u8"<dialog id=modal>A dialog</dialog>"
               + Repeated(1'000, [&](int32, const utf8_string &id)
                          { return u8"<p" + id + u8">" + sentence + sentence + u8"</p>"; }));
      report("sticky headers, 1000 paragraphs",
             u8"<style>h4 { position: sticky; top: 0; margin: 0; background: teal }</style>"
               + Repeated(1'000,
                          [&](int32 index, const utf8_string &id)
                          {
                            return (index % 20 ? u8"" : (index ? u8"</section><section>" : u8"<section>"))
                                   + utf8_string(index % 20 ? u8"" : u8"<h4>A header</h4>") + u8"<p" + id
                                   + u8">" + sentence + sentence + u8"</p>";
                          })
               + u8"</section>");
      report("table, 1000 rows of 6", u8"<table>"
                                        + Repeated(1'000,
                                                   [&](int32, const utf8_string &id)
                                                   {
                                                     return u8"<tr" + id
                                                            + u8"><td>One<td>Two words<td>3<td>A longer "
                                                              u8"cell of text<td>5.00<td>Six</tr>";
                                                   })
                                        + u8"</table>");
      // Too much in one container for all of it to be made again.
      report("column flexbox of 1000",
             u8"<div style='display: flex; flex-direction: column; gap: 4px'>"
               + Repeated(1'000, [&](int32, const utf8_string &id)
                          { return u8"<div" + id + u8">" + sentence + sentence + u8"</div>"; })
               + u8"</div>");
      report("wrapping flexbox of 1000",
             u8"<style>.w { display: flex; flex-wrap: wrap; gap: 8px } .w > div { width: 230px }</style><div "
             u8"class=w>"
               + Repeated(1'000, [&](int32, const utf8_string &id)
                          { return u8"<div" + id + u8">" + sentence + u8"</div>"; })
               + u8"</div>");
      report("form, 300 rows",
             Repeated(
               300,
               [&](int32, const utf8_string &id)
               {
                 return u8"<div" + id
                        + u8"><label>Name <input value=text></label> <select><option>One<option>Two</select> "
                          u8"<input type=checkbox> <button>Save</button></div>";
               }));
    }
  }

  TEST_CASE("Benchmark: a table's box layout costs", "[UI][.layout-table]")
  {
    ForEachBenchmarkPage(
      [](const std::string &name, const utf8_string &body)
      {
        if (name.starts_with("table, 1000"))
        {
          ReportLayoutCosts(name, body);
        }
      });
  }

  TEST_CASE("Benchmark: box layout costs", "[UI][.layout-benchmark]")
  {
    ForEachBenchmarkPage([](const std::string &name, const utf8_string &body)
                         { ReportLayoutCosts(name, body); });
  }

  namespace
  {
    /// @brief Lays out the page whose name starts with @p page for the first time over and over.
    void LayOutFirst(std::string_view page)
    {
      ForEachBenchmarkPage(
        [&](const std::string &name, const utf8_string &body)
        {
          if (!name.starts_with(page))
          {
            return;
          }
          View view({1'280, 800});
          view.LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' }</style>" + body);
          WaitForCommit(view);
          WaitForLoad(view);
          auto &document = view.Document();
          document.GetSettings().UsesBoxLayout = false;
          (void)document.UpdateLayout();
          for (auto pass = 0; pass < 60; ++pass)
          {
            auto tree = web::layout::BoxTree::Build(document);
            auto root = web::layout::LayoutBoxTree(tree, web::LayoutSize(1'280, 800));
            web::painting::RecordPaintedBounds(root);
          }
        });
    }
  }

  TEST_CASE("Benchmark: a page's first box layout, over and over to profile", "[UI][.layout-first]")
  {
    LayOutFirst("article, 1000");
  }

  TEST_CASE("Benchmark: a table's first box layout, over and over to profile", "[UI][.layout-first-table]")
  {
    LayOutFirst("table, 1000");
  }

  namespace
  {
    /// @brief Changes the height of something in the page whose name starts with @p page over and over.
    void ChangeHeights(std::string_view page, int32 count)
    {
      ForEachBenchmarkPage(
        [&](const std::string &name, const utf8_string &body)
        {
          if (!name.starts_with(page))
          {
            return;
          }
          View view({1'280, 800});
          view.LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' }</style>" + body);
          WaitForCommit(view);
          WaitForLoad(view);
          auto &document = view.Document();
          document.GetSettings().UsesBoxLayout = true;
          auto changed = document.GetElementById(u8"changed");
          REQUIRE(changed);
          for (auto pass = 0; pass < count; ++pass)
          {
            (void)changed->SetAttribute(u8"style",
                                        pass % 2 ? u8"padding-bottom:5px" : u8"padding-bottom:9px");
            (void)document.UpdateLayout();
            (void)view.Frame().View()->Placement();
          }
          document.GetSettings().UsesBoxLayout = false;
        });
    }
  }

  TEST_CASE("Benchmark: a grid item's height, over and over to profile", "[UI][.layout-grid-height]")
  {
    ChangeHeights("grid", 500);
  }

  TEST_CASE("Benchmark: a table row's height, over and over to profile", "[UI][.layout-table-height]")
  {
    ChangeHeights("table", 350);
  }

  namespace
  {
    /// @brief Reports how long the page @p body takes to paint a frame, layout and all, from its layers and
    /// from its box layout, after its element with the id `changed` changes, it's scrolled, or nothing does.
    void ReportFrameCosts(const std::string &name, const utf8_string &body)
    {
      static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
      (void)fonts;
      RepaintFixture fixture(1'280u, 800u);
      View view({1'280, 800});
      view.LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' }</style>" + body);
      WaitForCommit(view);
      WaitForLoad(view);
      if (const auto modal =
            DynamicDowncast<web::HTMLDialogElement>(view.Document().GetElementById(u8"modal")))
      {
        CHECK(!modal->ShowModal().HasException());
      }
      auto changed = view.Document().GetElementById(u8"changed");
      REQUIRE(changed);
      auto report = name + ":";
      for (auto usesBoxLayout : {false, true})
      {
        view.SetUsesBoxLayout(usesBoxLayout);
        (void)fixture.FrameCost(view);
        const auto median = [&](const auto &change)
        {
          std::vector<double> costs;
          for (auto pass = 0; pass < 10; ++pass)
          {
            change(pass);
            const auto cost = fixture.FrameCost(view);
            if (pass)
            {
              costs.push_back(cost);
            }
          }
          std::ranges::sort(costs);
          return costs[costs.size() / 2];
        };
        const auto nothing = median([](int32) {});
        const auto scroll =
          median([&](int32 pass) { view.Document().View()->SetScrollPosition({0, pass % 2 ? 40 : 80}); });
        const auto colour =
          median([&](int32 pass)
                 { (void)changed->SetAttribute(u8"style", pass % 2 ? u8"color:red" : u8"color:blue"); });
        const auto height = median(
          [&](int32 pass)
          {
            (void)changed->SetAttribute(u8"style",
                                        pass % 2 ? u8"padding-bottom:5px" : u8"padding-bottom:9px");
          });
        report += std::format("\n  {}: nothing {:.2f}, scroll {:.2f}, colour {:.2f}, height {:.2f}",
                              usesBoxLayout ? "box layout" : "layers", nothing, scroll, colour, height);
      }
      view.SetUsesBoxLayout(false);
      WARN(report);
    }
  }

  TEST_CASE("Benchmark: what scrolling on down a page costs", "[UI][GPU][.scroll-frames]")
  {
    ForEachBenchmarkPage(
      [](const std::string &name, const utf8_string &body)
      {
        static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
        (void)fonts;
        RepaintFixture fixture(1'280u, 800u);
        View view({1'280, 800});
        view.LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' }</style>" + body);
        WaitForCommit(view);
        WaitForLoad(view);
        auto report = name + ":";
        for (auto usesBoxLayout : {false, true})
        {
          view.SetUsesBoxLayout(usesBoxLayout);
          view.Document().View()->SetScrollPosition({});
          (void)fixture.FrameCost(view);
          std::vector<double> costs;
          std::vector<double> moves;
          for (auto frame = 1; frame <= 60; ++frame)
          {
            const auto start = std::chrono::steady_clock::now();
            view.Document().View()->SetScrollPosition({0, frame * 40});
            const auto moving =
              std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start);
            moves.push_back(moving.count());
            costs.push_back(fixture.FrameCost(view));
          }
          std::ranges::sort(costs);
          std::ranges::sort(moves);
          report += std::format("\n  {}: moving {:.2f}, then median {:.2f}, slowest {:.2f}",
                                usesBoxLayout ? "box layout" : "layers", moves[moves.size() / 2],
                                costs[costs.size() / 2], costs.back());
        }
        view.SetUsesBoxLayout(false);
        WARN(report);
      });
  }

  TEST_CASE("Benchmark: what scrolling a box costs", "[UI][GPU][.box-scroll-frames]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(1'280u, 800u);
    View view({1'280, 800});
    // A list beside a page's text, by itself or in a panel that clips it.
    const auto isInPanel = GENERATE(false, true);
    const auto [kind, style] = GENERATE(values<std::tuple<std::string, utf8_string>>(
      {{"", u8""}, {", positioned", u8"position: relative"}, {", on a line", u8"display: inline-block"}}));
    const auto lines = [](int32 count)
    {
      return Repeated(count, [](int32, const utf8_string &id)
                      { return u8"<p" + id + u8">The quick brown fox jumps over the <b>lazy</b> dog</p>"; });
    };
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; display: flex; font: 16px/1.4 'Liberation Sans' } "
      u8"#list { flex: none; width: 400px; height: 780px; overflow: auto } "
      u8"#panel { flex: none; height: 780px; overflow: hidden; border-radius: 8px }</style>"
      + utf8_string(isInPanel ? u8"<div id=panel>" : u8"") + u8"<div id=list style='" + style + u8"'>"
      + lines(1'000) + u8"</div>" + (isInPanel ? u8"</div>" : u8"") + u8"<div>" + lines(1'000) + u8"</div>");
    WaitForCommit(view);
    WaitForLoad(view);
    auto list = view.Document().GetElementById(u8"list");
    auto report =
      std::string(isInPanel ? "a list of 1000 in a panel" : "a list of 1000 beside text") + kind + ":";
    for (auto usesBoxLayout : {false, true})
    {
      view.SetUsesBoxLayout(usesBoxLayout);
      list->ScrollTo(0, 0);
      (void)fixture.FrameCost(view);
      const auto median = [&](const auto &positionAt)
      {
        std::vector<double> costs;
        for (auto frame = 1; frame <= 40; ++frame)
        {
          list->ScrollTo(0, positionAt(frame));
          costs.push_back(fixture.FrameCost(view));
        }
        std::ranges::sort(costs);
        return costs[costs.size() / 2];
      };
      const auto backAndForth = median([](int32 frame) { return frame % 2 ? 40 : 80; });
      const auto onwards = median([](int32 frame) { return 80 + frame * 40; });
      report += std::format("\n  {}: back and forth {:.2f}, onwards {:.2f}",
                            usesBoxLayout ? "box layout" : "layers", backAndForth, onwards);
    }
    view.SetUsesBoxLayout(false);
    WARN(report);
  }

  TEST_CASE("Benchmark: what painting a frame costs", "[UI][GPU][.layout-frames]")
  {
    ForEachBenchmarkPage([](const std::string &name, const utf8_string &body)
                         { ReportFrameCosts(name, body); });
  }

  namespace
  {
    KRYS_NODISCARD utf8_string AsUtf8(const std::string &text)
    {
      return utf8_string(text.begin(), text.end());
    }
  }

  TEST_CASE("Benchmark: what a frame of an animation costs", "[UI][GPU][.animation-frames]")
  {
    const auto [name, keyframes] = GENERATE(values<std::tuple<std::string, utf8_string>>({
      {"fading", u8"from { opacity: 1 } to { opacity: .2 }"},
      {"moving", u8"from { transform: none } to { transform: translate(300px, 90px) }"},
      {"colouring", u8"from { background: orange } to { background: teal }"},
    }));
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(1'280u, 800u);
    utf8_string body =
      u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' } @keyframes run { " + keyframes
      + u8" } #card { position: absolute; left: 100px; top: 100px; width: 300px; height: 200px; "
        u8"background: orange; animation: run 2s linear infinite alternate }</style><div id=card>A "
        u8"card</div>";
    for (auto paragraph = 0; paragraph < 1'000; ++paragraph)
    {
      body += u8"<p>Some text that the card goes over, long enough to be most of a line of the page</p>";
    }
    auto report = name + ":";
    for (auto usesBoxLayout : {false, true})
    {
      // A page of its own, as the other's layers would go on running it.
      View view({1'280, 800});
      view.SetUsesBoxLayout(usesBoxLayout);
      view.LoadHTML(body);
      WaitForCommit(view);
      WaitForLoad(view);
      auto time = web::html::EventLoop::Current().Now() + 1s;
      std::vector<double> costs;
      for (auto frame = 0; frame < 40; ++frame)
      {
        time += 16ms;
        const auto start = std::chrono::steady_clock::now();
        (void)view.Update(time);
        const std::chrono::duration<double, std::milli> updating = std::chrono::steady_clock::now() - start;
        const auto painting = fixture.FrameCost(view);
        if (frame >= 10)
        {
          costs.push_back(updating.count() + painting);
        }
      }
      view.SetUsesBoxLayout(false);
      std::ranges::sort(costs);
      report += std::format("\n  {}: a frame {:.2f}", usesBoxLayout ? "box layout" : "layers",
                            costs[costs.size() / 2]);
    }
    WARN(report);
  }

  TEST_CASE("Benchmark: what moving and fading a box with a layer costs", "[UI][GPU][.layer-frames]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(1'280u, 800u);
    View view({1'280, 800});
    utf8_string body =
      u8"<div id=card style='position: absolute; left: 100px; top: 100px; width: 300px; height: 200px; "
      u8"background: orange; will-change: transform; transform: translate(0, 0); opacity: .9'>A card</div>";
    for (auto paragraph = 0; paragraph < 1'000; ++paragraph)
    {
      body += u8"<p>Some text that the card goes over, long enough to be most of a line of the page</p>";
    }
    view.LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/1.4 'Liberation Sans' }</style>" + body);
    WaitForCommit(view);
    WaitForLoad(view);
    const auto card = view.Document().GetElementById(u8"card");
    REQUIRE(card);
    std::string report;
    for (const auto usesBoxLayout : {false, true})
    {
      view.SetUsesBoxLayout(usesBoxLayout);
      (void)fixture.FrameCost(view);
      const auto median = [&](const auto &styleFor)
      {
        std::vector<double> costs;
        for (auto pass = 0; pass < 40; ++pass)
        {
          (void)card->SetAttribute(u8"style",
                                   AsUtf8("position: absolute; left: 100px; top: 100px; width: 300px; "
                                          "height: 200px; background: orange; will-change: transform; "
                                          + styleFor(pass)));
          const auto cost = fixture.FrameCost(view);
          if (pass)
          {
            costs.push_back(cost);
          }
        }
        std::ranges::sort(costs);
        return costs[costs.size() / 2];
      };
      const auto move =
        median([](int32 pass)
               { return std::format("opacity: .9; transform: translate({}px, {}px)", pass * 3, pass); });
      const auto turn =
        median([](int32 pass) { return std::format("opacity: .9; transform: rotate({}deg)", pass + 1); });
      const auto fade =
        median([](int32 pass) { return std::format("transform: translate(0, 0); opacity: .{}", 10 + pass); });
      report += std::format("\n  {}: move {:.2f}, turn {:.2f}, fade {:.2f}",
                            usesBoxLayout ? "box layout" : "layers", move, turn, fade);
    }
    view.SetUsesBoxLayout(false);
    WARN(report);
  }

  TEST_CASE("Benchmark: what a change to a box layout costs", "[UI][.layout-breakdown]")
  {
    ForEachBenchmarkPage([](const std::string &name, const utf8_string &body)
                         { ReportChangeCosts(name, body); });
  }
}
