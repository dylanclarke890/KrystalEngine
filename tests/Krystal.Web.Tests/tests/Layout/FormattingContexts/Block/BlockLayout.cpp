#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"

#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web::layout::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    // The old engine's view is 800 by 600.
    constexpr auto BlockLayoutViewportSize = LayoutSize(800_lu, 600_lu);

    KRYS_NODISCARD utf8_string BlockLayoutRectText(const LayoutRect &rect) noexcept
    {
      StringBuilder builder;
      builder.Append(u8"(");
      builder.Append(rect.X().ToFloat());
      builder.Append(u8",");
      builder.Append(rect.Y().ToFloat());
      builder.Append(u8") ");
      builder.Append(rect.Width().ToFloat());
      builder.Append(u8"x");
      builder.Append(rect.Height().ToFloat());
      return krys::move(builder).ToString();
    }

    /// @brief Checks that each fragment's border box is where the render tree put its element's box.
    void CheckFragmentsMatchRenderTree(const BoxFragment &fragment, const BoxTree &tree) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        const auto *element = tree.GeneratingElement(*child.GeneratingBox);
        REQUIRE(element);
        INFO("element #" << Catch::Detail::stringify(element->Id()));
        const auto *renderer = DynamicDowncast<RenderBox>(element->Renderer());
        REQUIRE(renderer);
        CHECK(BlockLayoutRectText(child.BorderBoxRect) == BlockLayoutRectText(renderer->FrameRect()));
        CheckFragmentsMatchRenderTree(child, tree);
      }
    }

    /// @brief Lays @p markup out with both engines and compares them.
    void CheckBlockLayoutMatchesRenderTree(utf8_string markup) noexcept
    {
      ResolverFixture fixture {krys::move(markup)};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    }
  }

  TEST_CASE("BlockLayout: the fragment tree", "[Layout][BlockLayout]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>body { margin: 0 } )html"
                             u8R"html(#a { height: 50px; padding: 5px; border: 2px solid } )html"
                             u8R"html(#b { width: 100px; height: 20px; margin-left: 10px })html"
                             u8R"html(</style><body><div id=a><div id=b></div><p hidden></p></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    // The head and the hidden paragraph generate no boxes.
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x64\n"
             u8"    body at (0,0) size 800x64\n"
             u8"      div#a at (0,0) size 800x64\n"
             u8"        div#b at (17,7) size 100x20\n");
  }

  TEST_CASE("BlockLayout: widths and horizontal margins match the render tree",
            "[Layout][BlockLayout][css2:blockwidth]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>div { height: 10px } </style><body>)html"
      u8R"html(<div style="width: 50%"></div>)html"
      u8R"html(<div style="width: 200px; margin: 0 auto"></div>)html"
      u8R"html(<div style="width: 200px; margin-left: auto"></div>)html"
      u8R"html(<div style="width: 200px; margin-right: auto; margin-left: 30px"></div>)html"
      u8R"html(<div style="width: 900px; margin: 0 auto"></div>)html"
      u8R"html(<div style="margin: 0 5%; padding: 0 10%; border: 3px solid"></div>)html"
      u8R"html(<div style="box-sizing: border-box; width: 200px; padding: 10px; border: 5px solid"></div>)html"
      u8R"html(<div style="min-width: 900px"></div>)html"
      u8R"html(<div style="max-width: 100px; margin-left: auto"></div>)html"
      u8R"html(<div style="width: 100px; min-width: 150px; max-width: 120px"></div>)html"
      u8R"html(<div style="box-sizing: border-box; max-width: 50px; padding: 0 40px"></div>)html");
  }

  TEST_CASE("BlockLayout: heights match the render tree", "[Layout][BlockLayout][css2:normal-block]")
  {
    // Percentages resolve against a definite height, and are auto against an auto one. Nothing overflows the
    // viewport, where the render tree would make room for a scrollbar.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>html, body { height: 100%; margin: 0 } </style><body>)html"
      u8R"html(<div style="height: 50%; padding: 4px"><div style="height: 25%"></div></div>)html"
      u8R"html(<div style="display: flow-root; min-height: 30px"><div style="height: 50%"></div></div>)html"
      u8R"html(<div style="height: 100px; max-height: 40px"></div>)html"
      u8R"html(<div style="box-sizing: border-box; height: 20px; border: 4px solid; padding: 5px"></div>)html"
      u8R"html(<div style="box-sizing: border-box; height: 5px; padding: 5px"></div>)html");
  }

  TEST_CASE("BlockLayout: nested boxes match the render tree", "[Layout][BlockLayout]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><body>)html"
      u8R"html(<div style="padding: 1px; border: 2px solid"><div style="margin: 10px 20px; height: 10px"></div></div>)html"
      u8R"html(<div style="display: flow-root; padding: 3%">)html"
      u8R"html(<div style="height: 5px"></div><div style="display: none; height: 50px"></div>)html"
      u8R"html(<div style="width: 50%; padding-left: 10px"><div style="height: 7px; margin-left: 25%"></div></div>)html"
      u8R"html(</div>)html");
  }

  TEST_CASE("BlockLayout: sibling margins collapse as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-margins]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>div { height: 10px } </style><body style="padding: 1px">)html"
      u8R"html(<div style="margin-bottom: 20px"></div><div style="margin-top: 30px"></div>)html"
      u8R"html(<div style="margin-bottom: 20px"></div><div style="margin-top: -5px"></div>)html"
      u8R"html(<div style="margin-bottom: -10px"></div><div style="margin-top: -20px"></div>)html"
      u8R"html(<div style="margin: 5% 0"></div><div style="margin: 12px 0"></div>)html");
  }

  TEST_CASE("BlockLayout: parent and child margins collapse as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-margins]")
  {
    // The first child's top margin collapses with the body's 8px, and the last one's bottom margin too.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><body>)html"
      u8R"html(<div style="margin-top: 20px"><div style="margin-top: 30px; height: 10px"></div></div>)html"
      u8R"html(<div style="margin: 5px 0"><div><div style="margin: -15px 0 25px; height: 10px"></div></div></div>)html"
      u8R"html(<div style="padding-top: 1px"><div style="margin-top: 10px; height: 10px"></div></div>)html"
      u8R"html(<div style="border-bottom: 2px solid"><div style="margin-bottom: 10px; height: 10px"></div></div>)html"
      u8R"html(<div style="display: flow-root"><div style="margin: 10px 0; height: 10px"></div></div>)html"
      u8R"html(<div style="overflow: hidden"><div style="margin: 10px 0; height: 10px"></div></div>)html"
      u8R"html(<div style="height: 30px"><div style="margin: 10px 0; height: 10px"></div></div>)html"
      u8R"html(<div style="margin-bottom: 40px"><div style="margin-bottom: 15px; height: 10px"></div></div>)html");
  }

  TEST_CASE("BlockLayout: margins collapse through empty boxes as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-margins]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><body style="border: 1px solid">)html"
      u8R"html(<div style="height: 10px; margin-bottom: 10px"></div><div style="margin: 15px 0 25px"></div>)html"
      u8R"html(<div style="height: 10px"></div><div style="margin: 20px 0"><div style="margin: -30px 0"></div></div>)html"
      u8R"html(<div style="height: 10px"></div><div style="margin: 10px 0; height: 0"></div>)html"
      u8R"html(<div style="height: 10px; margin-bottom: 5px"></div><div style="margin: 10px 0; min-height: 1px"></div>)html"
      u8R"html(<div style="margin-top: 7px"><div style="margin-top: 12px"></div><div style="height: 10px"></div></div>)html"
      u8R"html(<div style="padding-bottom: 3px"><div style="margin: 9px 0"></div></div>)html"
      u8R"html(<div style="min-height: 40px"><div style="margin-bottom: 30px; height: 10px"></div></div>)html"
      u8R"html(<div style="height: 10px"></div>)html");
  }
}
