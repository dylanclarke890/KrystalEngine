#pragma once

#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Rendering/MultiColumn/RenderMultiColumnFlow.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web::layout::tests
{
  using css::tests::ResolverFixture;
  using web::tests::LoaderFixture;
  using web::tests::PageInFrameFixture;
  using web::tests::RunNetworkingTasks;

  // The old engine's view is 800 by 600.
  constexpr inline auto BlockLayoutViewportSize = LayoutSize(800_lu, 600_lu);

  // An 8x8 PNG of four coloured squares.
  constexpr inline uint8 BlockLayoutTestPNG[] = {
    137, 80, 78,  71, 13, 10,  26,  10,  0,   0,   0,   13,  73,  72, 68, 82, 0,  0,  0,   8,   0,   0,
    0,   8,  8,   2,  0,  0,   0,   75,  109, 41,  220, 0,   0,   0,  31, 73, 68, 65, 84,  120, 218, 99,
    184, 35, 39,  7,  71, 72,  204, 59,  12,  84,  148, 144, 219, 34, 7,  71, 31, 78, 136, 192, 17,  21,
    37,  0,  203, 44, 78, 193, 125, 220, 75,  179, 0,   0,   0,   0,  73, 69, 78, 68, 174, 66,  96,  130};

  KRYS_NODISCARD utf8_string BlockLayoutRectText(const LayoutRect &rect) noexcept;

  /// @brief The smallest rectangle in whole pixels that encloses @p rect, as the render tree reports lines'
  /// bounding boxes in their container (which can be at a fractional position in the view).
  KRYS_NODISCARD LayoutRect BlockLayoutEnclosingRect(const LayoutRect &rect) noexcept;

  KRYS_NODISCARD utf8_string BlockLayoutEnclosingRectText(const LayoutRect &rect) noexcept;

  /// @brief How far the render tree maps @p renderer, and what's in it, from where it is in the view: it
  /// flips a table row's or cell's location, which is from its section, against the table, so in a table
  /// whose block axis is flipped, it's off by what's between them (see KNOWN-ISSUES.md).
  KRYS_NODISCARD SizeF BlockLayoutTableFlipError(const RenderObject &renderer) noexcept;

  /// @brief @p rect moved from @p renderer's coordinates to the view's, through relative offsets and
  /// containing blocks.
  KRYS_NODISCARD LayoutRect BlockLayoutAbsoluteRect(const RenderObject &renderer, LayoutRect rect) noexcept;

  /// @brief The lines' bounding box @p lines of @p renderer in the view: the render tree keeps lines
  /// unflipped in the block direction, and maps points in `vertical-rl` from the right, so both corners are
  /// mapped.
  KRYS_NODISCARD LayoutRect BlockLayoutAbsoluteLinesRect(const RenderObject &renderer,
                                                         const auto &lines) noexcept;

  /// @brief Whether the inline box @p box holds a block-level box.
  KRYS_NODISCARD bool ContainsBlockInInlineBox(const Box &box) noexcept;

  /// @brief Checks that the text and inline boxes on @p fragment's lines, which is at @p offset, span what
  /// the render tree's text and inline renderers do.
  void CheckLinesMatchRenderTree(const BoxFragment &fragment, LayoutPoint offset,
                                 const BoxTree &tree) noexcept;

  /// @brief What the columns of @p flow, a multi-column container's flow thread in the render tree, show of
  /// @p rect, which is in the flow, all from the container's border box, its block-start edge where the
  /// block axis is flipped.
  KRYS_NODISCARD List<LayoutRect> RenderTreeColumnRects(const RenderMultiColumnFlow &flow,
                                                        const LayoutRect &rect) noexcept;

  /// @brief Checks that the fragments of each element's box under @p fragment, the multi-column container
  /// @p multicol's, are where its columns show the box in the render tree, but for those with no height,
  /// which don't show there.
  void CheckColumnContentMatchesRenderTree(const BoxFragment &fragment, const RenderBox &multicol,
                                           const BoxTree &tree) noexcept;

  /// @brief Checks that the multi-column container @p fragment has the render tree's @p multicol's columns,
  /// with the same in each.
  void CheckMulticolMatchesRenderTree(const BoxFragment &fragment, const RenderBox &multicol,
                                      const BoxTree &tree) noexcept;

  /// @brief The fragment under @p fragment of the box @p element generated in @p tree, or null.
  KRYS_NODISCARD const BoxFragment *FindBlockLayoutFragment(const BoxFragment &fragment, const BoxTree &tree,
                                                            const Element &element) noexcept;

  /// @brief Does as CheckFragmentsMatchRenderTree() with what's in the `<foreignObject>`s in @p svg that
  /// are only moved in the view, to which @p transform takes its user space.
  void CheckForeignContentMatchesRenderTree(const SVGFragment &svg, const AffineTransform &transform,
                                            const BoxTree &tree) noexcept;

  /// @brief Checks that each fragment's border box under @p fragment, which is at @p offset, is where the
  /// render tree put its element's box in the view, and that their lines match.
  void CheckFragmentsMatchRenderTree(const BoxFragment &fragment, LayoutPoint offset,
                                     const BoxTree &tree) noexcept;

  /// @brief The sizes of @p markup's table cells in the new pipeline, in tree order ("10x20 30x20").
  KRYS_NODISCARD utf8_string BlockLayoutCellSizes(utf8_string markup) noexcept;

  /// @brief @p markup, a document in no-quirks mode, with @p doctype in place of its `<!DOCTYPE html>`.
  KRYS_NODISCARD utf8_string WithDoctype(utf8_string markup, utf8_stringview doctype);

  constexpr inline auto LimitedQuirksDoctype =
    utf8_stringview {u8R"(<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.01 Transitional//EN" )"
                     u8R"("http://www.w3.org/TR/html4/loose.dtd">)"};

  /// @brief Lays @p markup out with both engines and compares them.
  void CheckBlockLayoutMatchesRenderTree(utf8_string markup) noexcept;

  /// @brief A document in no-quirks mode, unless @p doctype says otherwise, styled with @p style, whose
  /// text is in Ahem.
  KRYS_NODISCARD utf8_string BlockLayoutScene(utf8_stringview style, utf8_stringview body,
                                              utf8_stringview doctype);

  constexpr inline auto NoQuirksDoctype = utf8_stringview {u8"<!DOCTYPE html>"};

  /// @brief Lays out each of @p bodies, in a document styled with @p style, with both engines and compares
  /// them.
  void CheckBlockLayoutScenes(utf8_stringview style, std::initializer_list<utf8_stringview> bodies,
                              utf8_stringview doctype = NoQuirksDoctype);

  /// @brief The border box of each element in @p document that has a box, from the view's top left (an
  /// inline box's encloses its pieces on every line), as "x y width height", in tree order; empty for the
  /// others.
  KRYS_NODISCARD List<std::pair<RefPtr<Element>, utf8_string>> BlockLayoutElementRects(Document &document);

  /// @brief Lays out each of @p bodies, in a document styled with @p style, and checks that the elements
  /// with a `rect` attribute have their border boxes where it says, as "x y width height" from the view's
  /// top left.
  void CheckBlockLayoutRects(utf8_stringview style, std::initializer_list<utf8_stringview> bodies,
                             utf8_stringview doctype = NoQuirksDoctype);

  /// @brief A client whose menus show their options in their text's own direction, or as they're styled.
  struct BlockLayoutMenuClient final : WebClient
  {
    bool IsNatural {false};

    explicit BlockLayoutMenuClient(bool isNatural) noexcept : IsNatural(isNatural)
    {
    }

    void AttachRootGraphicsLayer(web::Frame &, GraphicsLayer *) noexcept final
    {
    }

    KRYS_NODISCARD bool SelectItemWritingDirectionIsNatural() const noexcept final
    {
      return IsNatural;
    }

    KRYS_NODISCARD bool SelectItemAlignmentFollowsMenuWritingDirection() const noexcept final
    {
      return false;
    }
  };
}
