#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web.Tests/Layout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/NavigationTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/SVGImageFiles.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderMenuList.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListItem.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/MultiColumn/RenderMultiColumnFlow.hpp"
#include "Krystal.Web/Rendering/MultiColumn/RenderMultiColumnSet.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderTextFragment.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableRow.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableSection.hpp"
#include <cmath>

namespace krys::web::layout::tests
{
  using css::tests::ResolverFixture;
  using web::tests::LoaderFixture;
  using web::tests::PageInFrameFixture;
  using web::tests::RunNetworkingTasks;

  namespace
  {
    // The old engine's view is 800 by 600.
    constexpr auto BlockLayoutViewportSize = LayoutSize(800_lu, 600_lu);

    // An 8x8 PNG of four coloured squares.
    constexpr uint8 BlockLayoutTestPNG[] = {
      137, 80, 78,  71, 13, 10,  26,  10,  0,   0,   0,   13,  73,  72, 68, 82, 0,  0,  0,   8,   0,   0,
      0,   8,  8,   2,  0,  0,   0,   75,  109, 41,  220, 0,   0,   0,  31, 73, 68, 65, 84,  120, 218, 99,
      184, 35, 39,  7,  71, 72,  204, 59,  12,  84,  148, 144, 219, 34, 7,  71, 31, 78, 136, 192, 17,  21,
      37,  0,  203, 44, 78, 193, 125, 220, 75,  179, 0,   0,   0,   0,  73, 69, 78, 68, 174, 66,  96,  130};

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

    /// @brief The smallest rectangle in whole pixels that encloses @p rect, as the render tree reports lines'
    /// bounding boxes in their container (which can be at a fractional position in the view).
    KRYS_NODISCARD LayoutRect BlockLayoutEnclosingRect(const LayoutRect &rect) noexcept
    {
      auto left = std::floor(rect.X().ToFloat());
      auto top = std::floor(rect.Y().ToFloat());
      auto right = std::ceil(rect.MaxX().ToFloat());
      auto bottom = std::ceil(rect.MaxY().ToFloat());
      return LayoutRect(LayoutUnit(left), LayoutUnit(top), LayoutUnit(right - left),
                        LayoutUnit(bottom - top));
    }

    KRYS_NODISCARD utf8_string BlockLayoutEnclosingRectText(const LayoutRect &rect) noexcept
    {
      return BlockLayoutRectText(BlockLayoutEnclosingRect(rect));
    }

    /// @brief How far the render tree maps @p renderer, and what's in it, from where it is in the view: it
    /// flips a table row's or cell's location, which is from its section, against the table, so in a table
    /// whose block axis is flipped, it's off by what's between them (see KNOWN-ISSUES.md).
    KRYS_NODISCARD SizeF BlockLayoutTableFlipError(const RenderObject &renderer) noexcept
    {
      for (const auto *ancestor = &renderer; ancestor; ancestor = ancestor->Parent())
      {
        const RenderTableSection *section = nullptr;
        if (const auto *row = DynamicDowncast<RenderTableRow>(*ancestor))
        {
          section = row->Section();
        }
        else if (const auto *cell = DynamicDowncast<RenderTableCell>(*ancestor))
        {
          section = cell->Section();
        }
        if (!section || !section->GetWritingMode().IsBlockFlipped())
        {
          continue;
        }
        const auto &box = Downcast<RenderBox>(*ancestor);
        auto location = box.Location();
        auto flipped = section->GetWritingMode().IsVertical()
                         ? LayoutPoint(section->Width() - location.X() - box.Width(), location.Y())
                         : LayoutPoint(location.X(), section->Height() - location.Y() - box.Height());
        auto sectionOrigin = section->LocalToAbsolute() + BlockLayoutTableFlipError(*section);
        auto mapped = box.LocalToAbsolute();
        return SizeF(sectionOrigin.X() + flipped.X().ToFloat() - mapped.X(),
                     sectionOrigin.Y() + flipped.Y().ToFloat() - mapped.Y());
      }
      return {};
    }

    /// @brief @p rect moved from @p renderer's coordinates to the view's, through relative offsets and
    /// containing blocks.
    KRYS_NODISCARD LayoutRect BlockLayoutAbsoluteRect(const RenderObject &renderer, LayoutRect rect) noexcept
    {
      auto origin = renderer.LocalToAbsolute() + BlockLayoutTableFlipError(renderer);
      rect.Move(LayoutUnit(origin.X()), LayoutUnit(origin.Y()));
      return rect;
    }

    /// @brief The lines' bounding box @p lines of @p renderer in the view: the render tree keeps lines
    /// unflipped in the block direction, and maps points in `vertical-rl` from the right, so both corners are
    /// mapped.
    KRYS_NODISCARD LayoutRect BlockLayoutAbsoluteLinesRect(const RenderObject &renderer,
                                                           const auto &lines) noexcept
    {
      auto rect = RectF(lines);
      if (!renderer.GetWritingMode().IsBlockFlipped())
      {
        return BlockLayoutAbsoluteRect(renderer, LayoutRect(rect));
      }
      auto error = BlockLayoutTableFlipError(renderer);
      auto first = renderer.LocalToAbsolute(rect.MinXMinYCorner()) + error;
      auto second = renderer.LocalToAbsolute(rect.MaxXMaxYCorner()) + error;
      return LayoutRect(RectF(PointF(std::min(first.X(), second.X()), std::min(first.Y(), second.Y())),
                              PointF(std::max(first.X(), second.X()), std::max(first.Y(), second.Y()))));
    }

    /// @brief Whether the inline box @p box holds a block-level box.
    KRYS_NODISCARD bool ContainsBlockInInlineBox(const Box &box) noexcept
    {
      auto *element = DynamicDowncast<ElementBox>(box);
      if (!element)
      {
        return false;
      }
      for (auto *child = element->FirstChild(); child; child = child->NextSibling())
      {
        if ((child->IsBlockLevelBox() && child->IsInFlow())
            || (child->IsInlineBox() && ContainsBlockInInlineBox(*child)))
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Checks that the text and inline boxes on @p fragment's lines, which is at @p offset, span what
    /// the render tree's text and inline renderers do.
    void CheckLinesMatchRenderTree(const BoxFragment &fragment, LayoutPoint offset,
                                   const BoxTree &tree) noexcept
    {
      List<std::pair<const Box *, LayoutRect>> boundingBoxes;
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          // Bounding boxes are taken in the container first, as the render tree takes them, and text's from
          // where it is between layout units.
          auto itemRect = item.Rect;
          if (Is<InlineTextBox>(*item.GeneratingBox))
          {
            auto vertical = fragment.GeneratingBox->Style().GetWritingMode().IsVertical();
            auto start = vertical ? item.TextTop : item.TextLeft;
            auto first = LayoutUnit::FromFloatFloor(start);
            auto last = LayoutUnit::FromFloatCeil(start + (item.LineRight - item.LineLeft));
            if (vertical)
            {
              itemRect.SetY(first);
              itemRect.SetHeight(last - first);
            }
            else
            {
              itemRect.SetX(first);
              itemRect.SetWidth(last - first);
            }
          }
          auto it = std::ranges::find(boundingBoxes, item.GeneratingBox.get(),
                                      &std::pair<const Box *, LayoutRect>::first);
          if (it == boundingBoxes.end())
          {
            boundingBoxes.emplace_back(item.GeneratingBox.get(), itemRect);
            continue;
          }
          auto left = std::min(it->second.X(), itemRect.X());
          auto top = std::min(it->second.Y(), itemRect.Y());
          it->second = LayoutRect(left, top, std::max(it->second.MaxX(), itemRect.MaxX()) - left,
                                  std::max(it->second.MaxY(), itemRect.MaxY()) - top);
        }
      }
      // The render tree encloses them unflipped in the block direction.
      auto writingMode = fragment.GeneratingBox->Style().GetWritingMode();
      auto flipsHorizontally = writingMode.IsVertical() && writingMode.IsBlockFlipped();
      auto flip = [&](const LayoutRect &rect)
      {
        return LayoutRect(fragment.BorderBoxRect.Width() - rect.MaxX(), rect.Y(), rect.Width(),
                          rect.Height());
      };
      for (auto &[box, rect] : boundingBoxes)
      {
        // One with no width (an empty inline box) keeps none.
        auto isEmpty = !rect.Width();
        rect =
          flipsHorizontally ? flip(BlockLayoutEnclosingRect(flip(rect))) : BlockLayoutEnclosingRect(rect);
        if (isEmpty)
        {
          rect.SetWidth(0_lu);
        }
        rect.MoveBy(offset);
        // An anonymous atomic inline-level box, such as an anonymous inline table, has no node.
        auto *node = tree.GeneratingNode(*box);
        if (!node)
        {
          continue;
        }
        auto *renderer = node->Renderer();
        // A first letter's box has its text's node; the render tree's text fragment knows its box.
        if (!Is<InlineTextBox>(*box) && Is<web::Text>(*node))
        {
          INFO("first letter of " << Catch::Detail::stringify(Downcast<web::Text>(*node).Data()));
          auto *textFragment = DynamicDowncast<RenderTextFragment>(renderer);
          auto *firstLetter =
            textFragment ? DynamicDowncast<RenderInline>(textFragment->FirstLetter()) : nullptr;
          REQUIRE(firstLetter);
          CHECK(BlockLayoutEnclosingRectText(rect)
                == BlockLayoutEnclosingRectText(
                  BlockLayoutAbsoluteLinesRect(*firstLetter, firstLetter->LinesBoundingBox())));
          continue;
        }
        if (auto *text = DynamicDowncast<RenderText>(renderer))
        {
          INFO("text " << Catch::Detail::stringify(Downcast<web::Text>(*node).Data()));
          CHECK(
            BlockLayoutEnclosingRectText(rect)
            == BlockLayoutEnclosingRectText(BlockLayoutAbsoluteLinesRect(*text, text->LinesBoundingBox())));
        }
        else if (auto *inlineRenderer = DynamicDowncast<RenderInline>(renderer))
        {
          // Around the blocks inside it, the render tree's bounding box takes in the lines around them in
          // its own way; the painting tests compare what's drawn there. In `vertical-lr`, it's mirrored in
          // its line (KNOWN-ISSUES.md).
          if (ContainsBlockInInlineBox(*box)
              || fragment.GeneratingBox->Style().GetWritingMode().ComputedWritingMode()
                   == StyleWritingMode::VerticalLr)
          {
            continue;
          }
          INFO("inline box #" << Catch::Detail::stringify(Downcast<Element>(*node).Id()));
          CHECK(BlockLayoutEnclosingRectText(rect)
                == BlockLayoutEnclosingRectText(
                  BlockLayoutAbsoluteLinesRect(*inlineRenderer, inlineRenderer->LinesBoundingBox())));
        }
      }
    }

    /// @brief What the columns of @p flow, a multi-column container's flow thread in the render tree, show of
    /// @p rect, which is in the flow, all from the container's border box, its block-start edge where the
    /// block axis is flipped.
    KRYS_NODISCARD List<LayoutRect> RenderTreeColumnRects(const RenderMultiColumnFlow &flow,
                                                          const LayoutRect &rect) noexcept
    {
      auto writingMode = flow.Style().GetWritingMode();
      auto isVertical = writingMode.IsVertical();
      auto logical = isVertical ? rect.TransposedRect() : rect;
      auto start = logical.Y() - flow.LogicalTop();
      auto end = start + logical.Height();
      List<LayoutRect> shown;
      for (const auto *set = flow.FirstMultiColumnSet(); set; set = set->NextSiblingMultiColumnSet())
      {
        for (uint32 index = 0; index < set->ColumnCount(); ++index)
        {
          auto columnStart =
            set->LogicalTopInFragmentedFlow() + set->ComputedColumnHeight() * static_cast<int32>(index);
          auto columnEnd =
            std::min(columnStart + set->ComputedColumnHeight(), set->LogicalBottomInFragmentedFlow());
          auto shownStart = std::max(start, columnStart);
          auto shownEnd = std::min(end, columnEnd);
          if (shownEnd < shownStart || (shownEnd == shownStart && (start != end || start == columnEnd)))
          {
            continue;
          }
          auto step = (flow.ColumnWidth() + set->ColumnGap()) * static_cast<int32>(index);
          auto part =
            LayoutRect(logical.X() + (writingMode.IsLogicalLeftInlineStart() ? step : -step),
                       set->LogicalTop() + shownStart - columnStart, logical.Width(), shownEnd - shownStart);
          shown.push_back(isVertical ? part.TransposedRect() : part);
        }
      }
      return shown;
    }

    /// @brief Checks that the fragments of each element's box under @p fragment, the multi-column container
    /// @p multicol's, are where its columns show the box in the render tree, but for those with no height,
    /// which don't show there.
    void CheckColumnContentMatchesRenderTree(const BoxFragment &fragment, const RenderBox &multicol,
                                             const BoxTree &tree) noexcept
    {
      List<std::pair<const Element *, List<utf8_string>>> fragments;
      auto collect = [&](this auto &self, const BoxFragment &parent, LayoutPoint offset) -> void
      {
        for (const auto &child : parent.Children)
        {
          auto borderBox = child.BorderBoxRect;
          borderBox.MoveBy(offset);
          const auto *element = tree.GeneratingElement(*child.GeneratingBox);
          if (element && !child.GeneratingBox->IsListMarkerBox())
          {
            auto found =
              std::ranges::find(fragments, element, &std::pair<const Element *, List<utf8_string>>::first);
            auto &rects = found == fragments.end()
                            ? fragments.emplace_back(element, List<utf8_string> {}).second
                            : found->second;
            auto isWhole = child.IsFirstForBox && child.IsLastForBox;
            if (isWhole || (borderBox.Height() && borderBox.Width()))
            {
              rects.push_back(BlockLayoutRectText(borderBox));
            }
          }
          self(child, borderBox.Location());
        }
      };
      collect(fragment, LayoutPoint {});
      for (auto &[element, rects] : fragments)
      {
        const auto *renderer = DynamicDowncast<RenderBox>(element->Renderer());
        if (!renderer)
        {
          continue;
        }
        INFO("element #" << Catch::Detail::stringify(element->Id()) << " in columns");
        auto shown = List<LayoutRect> {LayoutRect(LayoutPoint {}, renderer->FrameRect().Size())};
        for (const RenderObject *current = renderer; current && current != &multicol;
             current = current->Parent())
        {
          const auto *currentBox = DynamicDowncast<RenderBox>(*current);
          if (!currentBox)
          {
            continue;
          }
          auto inFlow = std::exchange(shown, {});
          for (auto &rect : inFlow)
          {
            rect.MoveBy(currentBox->Location());
            const auto *flow = DynamicDowncast<RenderMultiColumnFlow>(*current);
            auto parts = flow ? RenderTreeColumnRects(*flow, rect) : List<LayoutRect> {rect};
            shown.insert(shown.end(), parts.begin(), parts.end());
          }
        }
        auto expected = List<utf8_string> {};
        for (auto rect : shown)
        {
          if (multicol.Style().GetWritingMode().IsBlockFlipped())
          {
            rect.SetX(multicol.FrameRect().Width() - rect.MaxX());
          }
          expected.push_back(BlockLayoutRectText(rect));
        }
        // In nested columns, those of the outer ones come first, and the render tree's inner ones do.
        std::ranges::sort(rects);
        std::ranges::sort(expected);
        CHECK(rects == expected);
      }
    }

    /// @brief Checks that the multi-column container @p fragment has the render tree's @p multicol's columns,
    /// with the same in each.
    void CheckMulticolMatchesRenderTree(const BoxFragment &fragment, const RenderBox &multicol,
                                        const BoxTree &tree) noexcept
    {
      const auto *flow = Downcast<RenderBlockFlow>(multicol).MultiColumnFlow();
      REQUIRE(flow);
      CHECK(fragment.ColumnWidth == flow->ColumnWidth());
      const auto *set = flow->FirstMultiColumnSet();
      for (const auto &columnSet : fragment.ColumnSets)
      {
        REQUIRE(set);
        CHECK(columnSet.Top.ToFloat() == set->LogicalTop().ToFloat());
        CHECK(columnSet.ColumnHeight.ToFloat() == set->ComputedColumnHeight().ToFloat());
        CHECK(columnSet.ColumnCount == set->ColumnCount());
        set = set->NextSiblingMultiColumnSet();
      }
      CHECK(!set);
      CheckColumnContentMatchesRenderTree(fragment, multicol, tree);
    }

    /// @brief The fragment under @p fragment of the box @p element generated in @p tree, or null.
    KRYS_NODISCARD const BoxFragment *FindBlockLayoutFragment(const BoxFragment &fragment,
                                                              const BoxTree &tree,
                                                              const Element &element) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (tree.GeneratingElement(*child.GeneratingBox) == &element)
        {
          return &child;
        }
        if (const auto *found = FindBlockLayoutFragment(child, tree, element))
        {
          return found;
        }
      }
      return nullptr;
    }

    void CheckFragmentsMatchRenderTree(const BoxFragment &fragment, LayoutPoint offset,
                                       const BoxTree &tree) noexcept;

    /// @brief Does as CheckFragmentsMatchRenderTree() with what's in the `<foreignObject>`s in @p svg that
    /// are only moved in the view, to which @p transform takes its user space.
    void CheckForeignContentMatchesRenderTree(const SVGFragment &svg, const AffineTransform &transform,
                                              const BoxTree &tree) noexcept
    {
      for (const auto &child : svg.Children)
      {
        auto childTransform = transform * child.Transform;
        if (child.ForeignContent && childTransform.IsIdentityOrTranslation())
        {
          CheckFragmentsMatchRenderTree(
            *child.ForeignContent, LayoutPoint(childTransform.MapPoint(child.Viewport.Location())), tree);
        }
        CheckForeignContentMatchesRenderTree(child, childTransform, tree);
      }
    }

    /// @brief Checks that each fragment's border box under @p fragment, which is at @p offset, is where the
    /// render tree put its element's box in the view, and that their lines match.
    void CheckFragmentsMatchRenderTree(const BoxFragment &fragment, LayoutPoint offset,
                                       const BoxTree &tree) noexcept
    {
      CheckLinesMatchRenderTree(fragment, offset, tree);
      for (const auto &child : fragment.Children)
      {
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        // A floating first letter's box has its text's node; the render tree's text fragment knows its box.
        if (const auto *text = DynamicDowncast<web::Text>(tree.GeneratingNode(*child.GeneratingBox)))
        {
          INFO("first letter of " << Catch::Detail::stringify(text->Data()));
          auto *textFragment = DynamicDowncast<RenderTextFragment>(text->Renderer());
          auto *firstLetter =
            textFragment ? DynamicDowncast<RenderBox>(textFragment->FirstLetter()) : nullptr;
          REQUIRE(firstLetter);
          CHECK(BlockLayoutRectText(borderBox)
                == BlockLayoutRectText(BlockLayoutAbsoluteRect(
                  *firstLetter, LayoutRect(LayoutPoint {}, firstLetter->FrameRect().Size()))));
        }
        if (const auto *element = tree.GeneratingElement(*child.GeneratingBox))
        {
          INFO("element #" << Catch::Detail::stringify(element->Id())
                           << (child.GeneratingBox->IsListMarkerBox() ? "::marker" : ""));
          // A list marker's element is its list item.
          const auto *renderer = child.GeneratingBox->IsListMarkerBox()
                                   ? Downcast<RenderListItem>(*element->Renderer()).MarkerRenderer()
                                   : DynamicDowncast<RenderBox>(element->Renderer());
          REQUIRE(renderer);
          CHECK(BlockLayoutRectText(borderBox)
                == BlockLayoutRectText(BlockLayoutAbsoluteRect(
                  *renderer, LayoutRect(LayoutPoint {}, renderer->FrameRect().Size()))));
          // A menu's text has no node to compare it by.
          if (auto *menu = DynamicDowncast<RenderMenuList>(const_cast<RenderBox *>(renderer)))
          {
            auto textRect = LayoutRect {};
            REQUIRE(child.Children.size() == 1);
            for (const auto &line : child.Children.front().Lines)
            {
              for (const auto &item : line.Items)
              {
                textRect.Unite(item.Rect);
              }
            }
            const auto *text = DynamicDowncast<RenderText>(menu->InnerRenderer()->FirstChild());
            REQUIRE(text);
            // Its text's order doesn't show in where it is.
            const auto &contentStyle = child.Children.front().GeneratingBox->Style();
            const auto &expectedStyle = menu->InnerRenderer()->Style();
            CHECK(contentStyle.GetWritingMode() == expectedStyle.GetWritingMode());
            CHECK(contentStyle.UnicodeBidi() == expectedStyle.UnicodeBidi());
            CHECK(contentStyle.TextAlign() == expectedStyle.TextAlign());
            if (!textRect.IsEmpty())
            {
              textRect = BlockLayoutEnclosingRect(textRect);
              textRect.MoveBy(child.Children.front().BorderBoxRect.Location());
              textRect.MoveBy(borderBox.Location());
              CHECK(BlockLayoutEnclosingRectText(textRect)
                    == BlockLayoutEnclosingRectText(
                      BlockLayoutAbsoluteLinesRect(*text, text->LinesBoundingBox())));
            }
          }
          // A scroll container's scrollbars take room from its content, and it scrolls as far as its
          // content reaches.
          const auto *layer = renderer->HasLayer() ? renderer->Layer() : nullptr;
          if (const auto *scrollableArea = layer ? layer->GetScrollableArea() : nullptr)
          {
            // Its content box as it's laid out: ContentBoxRect() takes a scrollbar on the left off twice.
            CHECK(BlockLayoutRectText(child.ContentBoxRect)
                  == BlockLayoutRectText(
                    LayoutRect(renderer->ContentBoxLocation(),
                               LayoutSize(renderer->ContentBoxWidth(), renderer->ContentBoxHeight()))));
            CHECK(child.HasVerticalScrollbar == scrollableArea->HasVerticalScrollbar());
            CHECK(child.HasHorizontalScrollbar == scrollableArea->HasHorizontalScrollbar());
            if (renderer->HasPotentiallyScrollableOverflow())
            {
              CHECK(RoundToInt(child.ScrollableOverflow.Width()) == scrollableArea->ScrollWidth());
              CHECK(RoundToInt(child.ScrollableOverflow.Height()) == scrollableArea->ScrollHeight());
            }
            else
            {
              auto overflow = renderer->LayoutOverflowRect();
              renderer->FlipForWritingMode(overflow);
              CHECK(BlockLayoutEnclosingRectText(child.ScrollableOverflow)
                    == BlockLayoutEnclosingRectText(overflow));
            }
          }
          if (!child.ColumnSets.empty())
          {
            CheckMulticolMatchesRenderTree(child, *renderer, tree);
            continue;
          }
        }
        if (child.SVG)
        {
          const auto &svg = child.SVG->Content;
          CheckForeignContentMatchesRenderTree(
            svg, AffineTransform::CreateTranslation(ToSizeF(PointF(borderBox.Location()))) * svg.Transform,
            tree);
        }
        // An operator's glyphs take its text's place, so where that is doesn't show.
        if (child.Math && child.Math->Drawing.HidesContent)
        {
          continue;
        }
        CheckFragmentsMatchRenderTree(child, borderBox.Location(), tree);
      }
    }
  }

  void CheckDocumentLayoutMatchesRenderTree(Document &document) noexcept
  {
    (void)document.UpdateLayout();
    auto tree = BoxTree::Build(document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    ApplyStickyPositions(fragments);
    // The viewport's scrollbars take room from the initial containing block, as the frame view's do.
    const auto &view = *document.View();
    CHECK(BlockLayoutRectText(LayoutRect(LayoutPoint {}, fragments.BorderBoxRect.Size()))
          == BlockLayoutRectText(
            LayoutRect(0_lu, 0_lu, LayoutUnit(view.VisibleWidth()), LayoutUnit(view.VisibleHeight()))));
    CHECK(fragments.HasVerticalScrollbar == static_cast<bool>(view.VerticalScrollbar()));
    CHECK(fragments.HasHorizontalScrollbar == static_cast<bool>(view.HorizontalScrollbar()));
    CHECK(SnappedRectI(fragments.ScrollableOverflow).Size() == view.ContentsSize());
    CheckFragmentsMatchRenderTree(fragments, LayoutPoint {}, tree);
  }

  namespace
  {
    /// @brief The sizes of @p markup's table cells in the new pipeline, in tree order ("10x20 30x20").
    KRYS_NODISCARD utf8_string BlockLayoutCellSizes(utf8_string markup) noexcept
    {
      ResolverFixture fixture {krys::move(markup)};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      StringBuilder builder;
      auto append = [&](this auto &self, const BoxFragment &fragment) -> void
      {
        if (fragment.GeneratingBox->IsTableCell())
        {
          builder.Append(builder.IsEmpty() ? u8"" : u8" ");
          builder.Append(fragment.BorderBoxRect.Width().ToFloat());
          builder.Append(u8"x");
          builder.Append(fragment.BorderBoxRect.Height().ToFloat());
        }
        for (const auto &child : fragment.Children)
        {
          self(child);
        }
      };
      append(LayoutBoxTree(tree, BlockLayoutViewportSize));
      return krys::move(builder).ToString();
    }

    /// @brief @p markup, a document in no-quirks mode, with @p doctype in place of its `<!DOCTYPE html>`.
    KRYS_NODISCARD utf8_string WithDoctype(utf8_string markup, utf8_stringview doctype)
    {
      auto noQuirks = utf8_stringview {u8"<!DOCTYPE html>"};
      krys_assert(markup.starts_with(noQuirks));
      return utf8_string(doctype) + markup.substr(noQuirks.size());
    }

    constexpr auto LimitedQuirksDoctype =
      utf8_stringview {u8R"(<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.01 Transitional//EN" )"
                       u8R"("http://www.w3.org/TR/html4/loose.dtd">)"};

    /// @brief Lays @p markup out with both engines and compares them.
    void CheckBlockLayoutMatchesRenderTree(utf8_string markup) noexcept
    {
      ResolverFixture fixture {krys::move(markup)};
      CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    }

    /// @brief A document in no-quirks mode, unless @p doctype says otherwise, styled with @p style, whose
    /// text is in Ahem.
    KRYS_NODISCARD utf8_string BlockLayoutScene(utf8_stringview style, utf8_stringview body,
                                                utf8_stringview doctype)
    {
      return WithDoctype(AhemDocument(utf8_string(style), utf8_string(body)), doctype);
    }

    constexpr auto NoQuirksDoctype = utf8_stringview {u8"<!DOCTYPE html>"};

    /// @brief Lays out each of @p bodies, in a document styled with @p style, with both engines and compares
    /// them.
    void CheckBlockLayoutScenes(utf8_stringview style, std::initializer_list<utf8_stringview> bodies,
                                utf8_stringview doctype = NoQuirksDoctype)
    {
      for (auto body : bodies)
      {
        CAPTURE(utf8_string(body));
        CheckBlockLayoutMatchesRenderTree(BlockLayoutScene(style, body, doctype));
      }
    }

    /// @brief The border box of each element in @p document that has a box, from the view's top left (an
    /// inline box's encloses its pieces on every line), as "x y width height", in tree order; empty for the
    /// others.
    KRYS_NODISCARD List<std::pair<RefPtr<Element>, utf8_string>> BlockLayoutElementRects(Document &document)
    {
      (void)document.UpdateStyleIfNeeded();
      auto tree = BoxTree::Build(document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      ApplyStickyPositions(fragments);
      HashMap<const Element *, LayoutRect> rects;
      auto collect = [&](this auto &self, const BoxFragment &fragment, LayoutPoint offset) -> void
      {
        for (const auto &line : fragment.Lines)
        {
          for (const auto &item : line.Items)
          {
            const auto *element = item.GeneratingBox && item.GeneratingBox->IsInlineBox()
                                    ? tree.GeneratingElement(*item.GeneratingBox)
                                    : nullptr;
            if (element)
            {
              auto rect = item.Rect;
              rect.MoveBy(offset);
              if (auto [entry, isFirst] = rects.try_emplace(element, rect); !isFirst)
              {
                entry->second.UniteEvenIfEmpty(rect);
              }
            }
          }
        }
        for (const auto &child : fragment.Children)
        {
          auto rect = child.BorderBoxRect;
          rect.MoveBy(offset);
          if (!child.GeneratingBox->IsListMarkerBox())
          {
            if (const auto *element = tree.GeneratingElement(*child.GeneratingBox))
            {
              rects.insert_or_assign(element, rect);
            }
          }
          self(child, rect.Location());
        }
      };
      collect(fragments, LayoutPoint {});

      List<std::pair<RefPtr<Element>, utf8_string>> elementRects;
      auto elements = document.GetElementsByTagName(u8"*");
      for (size_t index = 0; index < elements->Length(); ++index)
      {
        auto element = elements->Item(index);
        StringBuilder text;
        if (auto entry = rects.find(element.get()); entry != rects.end())
        {
          const auto &rect = entry->second;
          for (auto value : {rect.X(), rect.Y(), rect.Width(), rect.Height()})
          {
            text.Append(text.IsEmpty() ? u8"" : u8" ");
            text.Append(value.ToFloat());
          }
        }
        elementRects.emplace_back(krys::move(element), krys::move(text).ToString());
      }
      return elementRects;
    }

    /// @brief Lays out each of @p bodies, in a document styled with @p style, and checks that the elements
    /// with a `rect` attribute have their border boxes where it says, as "x y width height" from the view's
    /// top left.
    void CheckBlockLayoutRects(utf8_stringview style, std::initializer_list<utf8_stringview> bodies,
                               utf8_stringview doctype = NoQuirksDoctype)
    {
      for (auto body : bodies)
      {
        CAPTURE(utf8_string(body));
        ResolverFixture fixture {BlockLayoutScene(style, body, doctype)};
        auto count = 0;
        for (const auto &[element, rect] : BlockLayoutElementRects(*fixture.Document))
        {
          if (auto expected = element->GetAttribute(u8"rect"))
          {
            CHECK(DOMString(rect) == *expected);
            ++count;
          }
        }
        CHECK(count > 0);
      }
    }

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

  TEST_CASE("BlockLayout: generated content matches the render tree", "[Layout][BlockLayout][css-content-3]")
  {
    // ::before and ::after generate boxes before and after their host's content, showing their content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"#a::before { content: 'xx ' } #a::after { content: ' yyy'; font-size: 20px }"
      u8"#b::before { content: 'block'; display: block; border: 2px solid } #b::after { content: ''; "
      u8"display: block; height: 7px }"
      u8"#c::before { content: 'float'; float: right } #d::after { content: 'abs'; position: absolute; top: "
      u8"0; right: 0 }"
      u8"#e::before { content: 'cap'; text-transform: uppercase; display: inline-block; padding: 3px }"
      u8"#f::before { content: none } #f::after { content: 'x'; display: none } #g::before { content: 'c'; "
      u8"display: contents }"
      u8"#h::before { content: 'cell'; display: table-cell } #i::before { content: 'm' }",
      u8R"html(<p id=a>text</p><div id=b>inner</div><p id=c>c</p><p id=d style="position: relative">d</p>)html"
      u8R"html(<p id=e>e</p><p id=f>f</p><p id=g>g</p><div id=h style="display: table">t</div>)html"
      u8R"html(<ul><li id=i>item</li></ul><p><span id=a2 style="font-size: 20px">s <span id=a>t</span></span></p>)html"));
  }

  TEST_CASE("BlockLayout: generated counters match the render tree",
            "[Layout][BlockLayout][css-lists-3:counters]")
  {
    // Counters are reset, incremented and set through the document, nesting where they're reset again, and
    // shown by counter() and counters(); list items count list-item.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { counter-reset: s 7 } h2 { counter-increment: s 3; counter-reset: sub } h3 { "
      u8"counter-increment: sub }"
      u8"h2::before { content: counter(s) '. ' } h3::before { content: counter(s) '.' counter(sub, "
      u8"upper-roman) ' ' }"
      u8".set { counter-set: s 100 } ol { counter-reset: n } li { counter-increment: n }"
      u8"li::after { content: ' ' counters(n, '.') ' ' counter(list-item) } .missing::after { content: "
      u8"counter(none) }",
      u8R"html(<h2>a</h2><h3>b</h3><h3>c</h3><h2 class=set>d</h2><h3>e</h3>)html"
      u8R"html(<ol><li id=l1>x</li><li id=l2>y<ol><li id=l3>z</li><li id=l4>w</li></ol></li><li id=l5>v</li></ol><ol reversed><li id=l6>r</li><li id=l7>q</li></ol>)html"
      u8R"html(<p class=missing>m</p>)html"));
    // Style containment scopes them: inside, they start afresh, and their changes stay there.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { counter-reset: c 8 } p { counter-increment: c } p::before { content: counter(c) ' ' }"
      u8".contain { contain: style }",
      u8R"html(<p>a</p><div class=contain><p>b</p><p>c</p></div><p>d</p><div class=contain style="counter-reset: c 98">)html"
      u8R"html(<p>e</p></div><p>f</p>)html"));
  }

  TEST_CASE("BlockLayout: generated images match the render tree", "[Layout][BlockLayout][css-images-3]")
  {
    // An image with no natural size, such as a gradient, as a list marker is as large as a bullet.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul { list-style-image: linear-gradient(red, blue) }",
      u8R"html(<ul><li id=c1>z</li><li id=c2 style="list-style-position: inside">w</li></ul>)html"));

    // As content, it takes the default object size, where the render tree stretches it to fill the view.
    ResolverFixture fixture {
      AhemDocument(u8"p::before { content: linear-gradient(red, blue) }", u8"<p>x</p>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    auto imageSizes = List<LayoutSize> {};
    auto find = [&](this auto &self, const BoxFragment &fragment) -> void
    {
      if (fragment.GeneratingBox->IsImage())
      {
        imageSizes.push_back(fragment.BorderBoxRect.Size());
      }
      for (const auto &child : fragment.Children)
      {
        self(child);
      }
    };
    find(fragments);
    REQUIRE(imageSizes.size() == 1);
    CHECK(imageSizes[0] == LayoutSize(300, 150));
  }

  TEST_CASE("BlockLayout: what keyword widths make a shrink-to-fit container",
            "[Layout][BlockLayout][css-sizing-3:intrinsic-contribution]")
  {
    // A keyword's is the content's own width, as a minimum or maximum too, whatever the box's width;
    // `stretch` asks for nothing but fills what others make it.
    using Case = Pair<utf8_string, utf8_string>;
    auto [content, expected] = GENERATE(
      values<Case>({{u8"<div style='width: min-content'>aa a</div>", u8"20x20"},
                    {u8"<div style='width: max-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: fit-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 10px; min-width: max-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 10px; min-width: min-content'>aa a</div>", u8"20x20"},
                    {u8"<div style='width: 10px; min-width: fit-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 90px; max-width: max-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 90px; max-width: min-content'>aa a</div>", u8"20x20"},
                    {u8"<div style='width: 10px; min-width: stretch'>a</div><div>aaa</div>", u8"30x20"},
                    {u8"<div style='width: 50px; max-width: stretch'>a</div>", u8"50x10"}}));
    CAPTURE(content);
    ResolverFixture fixture {
      AhemDocument(u8"#a { float: left }", u8"<section id=a>" + content + u8"</section>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.contains(u8"section#a at (0,0) size " + expected + u8"\n"));
  }

  TEST_CASE("BlockLayout: quirks mode percentage heights match the render tree",
            "[Layout][BlockLayout][quirks]")
  {
    // In quirks mode, a percentage height resolves against the nearest ancestor with a definite height, and
    // the body and html fill the viewport.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<style>div { border: 1px solid } .p { height: 50% }</style>)html"
      u8R"html(<div style="height: 200px"><div><div class=p><div class=p></div></div></div></div>)html"
      u8R"html(<div style="height: 100px; padding: 5px"><div><span><img class=p></span></div></div>)html"
      u8R"html(<div style="position: absolute; height: 80px"><div><div class=p></div></div></div>)html");
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<body style="margin: 10px; border: 2px solid; padding: 3px"><div style="height: 50%"></div></body>)html");
  }

  TEST_CASE("BlockLayout: blocks inside inline boxes match the render tree",
            "[Layout][BlockLayout][css-display-3]")
  {
    // A block inside an inline box splits it around the block, which goes between the lines before and after.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"span { border: 2px solid; padding: 0 3px; margin: 0 4px } div { height: 10px; margin: 5px 0 }",
      u8"<section>a <span id=s>b <em id=i>c<div id=d1>d</div>e</em> f<div id=d2></div></span> g</section>"));
    // Their margins collapse with each other's, and one may come first or last; a float shrinks to fit them.
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"div { height: 10px; margin: 8px 0 } .m { margin: 3px 2px 12px }",
                   u8"<section><span id=s><div id=d1></div><div id=d2 class=m>x</div><i><b><div "
                   u8"id=d3></div></b></i></span></section>"
                   u8"<section style='float: left'>a<span id=s2>bb<div id=d4 style='height: auto'>ccc "
                   u8"ddd</div></span></section>"));
  }

  TEST_CASE("BlockLayout: generated quotes match the render tree",
            "[Layout][BlockLayout][css-content-3:quotes]")
  {
    // Quotes nest through the document, each level taking its pair from quotes; a close quote outside any
    // shows nothing.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"q::before { content: open-quote } q::after { content: close-quote } .n::before { content: "
      u8"no-open-quote }"
      u8".c::after { content: close-quote } .a { quotes: auto }",
      u8R"html(<p style="quotes: 'a' 'b' 'cc' 'ddd'">x <q>y <q>z <q>w</q></q></q> <span class=c>v</span></p>)html"
      u8R"html(<p><q>s</q> <span class=n>t <q>u</q></span> <span class=c>v</span></p><p class=a><q>auto</q></p>)html"));
  }

  TEST_CASE("BlockLayout: display: contents matches the render tree",
            "[Layout][BlockLayout][css-display-3:contents]")
  {
    // An element with display: contents leaves its children's boxes in its place, its text styled by it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"",
      u8R"html(<div id=a style="display: contents; border: 5px solid"><p id=a1>x</p>xx <span id=a2>y</span></div>)html"
      u8R"html(<p>a <span id=b style="display: contents; font-size: 20px">bb <b id=b1>c</b></span> d</p>)html"
      u8R"html(<ul><div style="display: contents"><li id=c1>x</li><li id=c2>x</li></div></ul>)html"
      u8R"html(<table><tbody style="display: contents"><tr><td id=d1>x</td></tr></tbody></table>)html"
      u8R"html(<section><div style="display: contents"> <p id=e1>x</p> <p id=e2>y</p> </div></section>)html"
      u8R"html(<table><tbody style="display: contents"> <tr> <td id=f1>x</td> </tr> </tbody></table>)html"));
  }

  TEST_CASE("BlockLayout: list items in style containment match the render tree",
            "[Layout][BlockLayout][css-contain-2]")
  {
    // Style containment scopes a list's numbering: items inside it start their own list.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"li { list-style-position: inside }",
      u8R"html(<ol start=9><li id=a1>x</li><div style="contain: style"><li id=a2>x</li><li id=a3>x</li></div><li id=a4>x</li>)html"
      u8R"html(</ol><ol start=9><li id=b1>x</li><div style="contain: content"><div><li id=b2>x</li></div></div></ol>)html"));
  }

  TEST_CASE("BlockLayout: list image markers match the render tree", "[Layout][BlockLayout][css-lists]")
  {
    // A list-style-image replaces the bullet, as large as the image, inside or outside the line; one that
    // fails to load leaves the bullet.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } ul { list-style-image: url(file:///image.png); )html"
      u8R"html(margin: 0 0 4px 40px }</style><ul><li id=a1>x</li><li id=a2 style="list-style-position: inside">xx</li>)html"
      u8R"html(<li id=a3 style="list-style-image: none">x</li></ul><ul style="list-style-type: none"><li id=b1>x</li></ul>)html"
      u8R"html(<ul style="list-style-image: url(file:///missing.png)"><li id=c1>x</li></ul>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: transformed text matches the render tree",
            "[Layout][BlockLayout][css-text:text-transform]")
  {
    // Each text box shows its text as the render tree's renderer does once text-transform applies,
    // capitalizing words across inline boxes but not after blocks or line breaks.
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><p style="text-transform: uppercase">one <span>two</span></p>)html"
      u8R"html(<p style="text-transform: capitalize">alpha be<span>ta</span> <b>gamma</b><br>delta)html"
      u8R"html(<span style="float: left">x</span>y<img>z</p><p style="text-transform: lowercase">MIXED Case</p>)html"
      u8R"html(<div style="text-transform: capitalize">ab<div>cd</div>ef <span style="text-transform: none">gh</span>)html"
      u8R"html( ij</div><p style="text-transform: full-width">wide 12</p>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto checked = 0;
    auto check = [&](this auto &self, const Box &box) -> void
    {
      if (auto *text = DynamicDowncast<InlineTextBox>(box))
      {
        if (auto *renderer = DynamicDowncast<RenderText>(tree.GeneratingNode(box)->Renderer()))
        {
          INFO("text " << Catch::Detail::stringify(Downcast<web::Text>(*tree.GeneratingNode(box)).Data()));
          CHECK(text->Content() == renderer->Text());
          ++checked;
        }
        return;
      }
      if (auto *element = DynamicDowncast<ElementBox>(box))
      {
        for (auto *child = element->FirstChild(); child; child = child->NextSibling())
        {
          self(*child);
        }
      }
    };
    check(tree.Root());
    CHECK(checked >= 16);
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
      u8R"html(<div style="height: 10px"></div>)html");
  }

  TEST_CASE("BlockLayout: lines of text", "[Layout][BlockLayout]")
  {
    ResolverFixture fixture {
      AhemDocument(u8"", u8R"html(<div id=a style="width: 50px">xx xxx xxxx</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x30\n"
             u8"    body at (0,0) size 800x30\n"
             u8"      div#a at (0,0) size 50x30\n"
             u8"        line at (0,0) size 50x10\n"
             u8"          \"xx\" at (0,0) size 20x10\n"
             u8"        line at (0,10) size 50x10\n"
             u8"          \"xxx\" at (0,10) size 30x10\n"
             u8"        line at (0,20) size 50x10\n"
             u8"          \"xxxx\" at (0,20) size 40x10\n");
  }

  TEST_CASE("BlockLayout: text matches the render tree", "[Layout][BlockLayout]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px } .c { text-align: center } .r { text-align: right }",
      u8R"html(<p>xxx xx xxxx x xxxxx xx</p><p class=c>xxx xx xxxx x xxxxx xx</p><p class=r>xx xxxxx x</p>)html"
      u8R"html(<div style="line-height: 30px; padding: 3px; border: 2px solid">xx<br>xx<br><br>x</div>)html"
      u8R"html(<div style="white-space: pre">a  b
 c</div>)html"
      u8R"html(<div>x<span style="font-size: 20px">x</span>x <span style="font-size: 5px">xx</span></div>)html"));
  }

  TEST_CASE("BlockLayout: text spacing and indentation match the render tree", "[Layout][BlockLayout]")
  {
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-indent: 15px">xxx xx xxxx x xxxxx</p><p style="text-indent: 20%">xx xx xx xx</p>)html"
      u8R"html(<p style="text-indent: -10px; padding-left: 10px">xx xxx xxx</p>)html"
      u8R"html(<p style="text-indent: 10px each-line">xx<br>xx xx xx xx</p>)html"
      u8R"html(<p style="text-indent: 10px hanging">xx xxx xxx xx</p>)html"
      u8R"html(<p style="direction: rtl; text-indent: 12px">xx xxx xxx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="letter-spacing: 3px">xx xxx xxxx</p><p style="word-spacing: 7px">xx xxx xx x</p>)html"
      u8R"html(<p style="letter-spacing: -1px">xxx xxx xxxx</p><p style="word-spacing: 50%">x xx xxx</p>)html"
      u8R"html(<p><span style="letter-spacing: 4px">xx</span>xx <span style="word-spacing: 5px">x x</span></p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-align: justify">xx x xxx xx xxx x xx xxxx</p>)html"
      u8R"html(<p style="text-align: justify; text-align-last: justify">xx x xxx xx x</p>)html"
      u8R"html(<p style="text-align: justify; text-justify: inter-character">xx x xxx xx xxx x</p>)html"
      u8R"html(<p style="text-align: start; text-align-last: end">xx x xxx xx xxx</p>)html"
      u8R"html(<p style="text-align: justify">xx <span style="padding: 0 3px">x xx</span> xxx xx x</p>)html"));
    CAPTURE(4);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px }",
      u8R"html(<p style="word-break: break-all">xxxxxxxxxxxx xx</p><p style="overflow-wrap: anywhere">xxxxxxxxx xx</p>)html"
      u8R"html(<p style="overflow-wrap: break-word">xxxxxxxxx xx</p><p style="word-break: keep-all">xx-xx xx</p>)html"
      u8R"html(<p style="line-break: anywhere">xxxxxxxx x</p><div style="width: min-content; overflow-wrap: anywhere">)html"
      u8R"html(xxxxxx</div><div style="width: min-content; word-break: break-all">xx xxx</div>)html"));
    CAPTURE(5);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 75px }",
      u8R"html(<p style="hyphens: manual">xxx&shy;xxx&shy;xxx xx</p><p style="hyphens: none">xxx&shy;xxx&shy;xxx</p>)html"
      u8R"html(<p style="hyphens: manual; hyphenate-character: '=='">xxx&shy;xxxxx&shy;xx</p>)html"));
    CAPTURE(6);
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"div { white-space: pre }",
                   u8"<div>x\tx\txx\tx</div><div style=\"tab-size: 3\">x\tx\txx</div><div style=\"tab-size: "
                   u8"25px\">x\txx\tx</div>"
                   u8"<div style=\"white-space: pre-wrap; width: 45px\">xx  xx   xx    x</div>"
                   u8"<div style=\"white-space: pre-line; width: 45px\">xx  xx\nxx    x</div>"
                   u8"<div style=\"white-space: break-spaces; width: 45px\">xx  xx   xx    x</div>"
                   u8"<div style=\"white-space: nowrap; width: 25px\">xx xx xx</div>"
                   u8"<div style=\"white-space-collapse: preserve-breaks\">xx  xx\nxx</div>"
                   u8"<div style=\"white-space: preserve-spaces; width: 45px\">xx  xx \n\t xx  \n  x</div>"
                   u8"<div style=\"white-space: preserve-spaces nowrap; width: 45px\">\txx\nxx  x</div>"));
    CAPTURE(7);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"",
      u8R"html(<p>xx <span style="unicode-bidi: bidi-override; direction: rtl">abc de</span> xx</p>)html"
      u8R"html(<p>xx <span style="unicode-bidi: isolate; direction: rtl">ab c</span> x <bdo dir=rtl>xy z</bdo></p>)html"
      u8R"html(<p dir=rtl>xx <span style="unicode-bidi: embed; direction: ltr">ab c</span> x</p>)html"
      u8R"html(<p style="unicode-bidi: plaintext">xx yy</p><p dir=auto>xx</p>)html"
      u8R"html(<p>ab <span style="unicode-bidi: isolate-override; direction: rtl">cd ef</span></p>)html"));
    CAPTURE(8);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-transform: uppercase; letter-spacing: 2px">xx xx</p>)html"
      u8R"html(<p style="font-size: 13px; line-height: 1.7">xx xx xx xx xx xx</p>)html"
      u8R"html(<p style="line-height: 5px">xx <span style="font-size: 20px">x</span> xx</p>)html"
      u8R"html(<p>x<span style="vertical-align: super">x</span><span style="vertical-align: sub">x</span>)html"
      u8R"html(<span style="vertical-align: 5px">x</span><span style="vertical-align: text-top; font-size: 5px">x</span>)html"
      u8R"html(<span style="vertical-align: text-bottom; font-size: 5px">x</span><span style="vertical-align: middle; )html"
      u8R"html(font-size: 5px">x</span><span style="vertical-align: -30%">x</span></p>)html"
      u8R"html(<p style="word-spacing: 3px; text-align: center">x x</p><p style="text-align: match-parent">x</p>)html"));
  }

  TEST_CASE("BlockLayout: line breaks and word break opportunities match the render tree",
            "[Layout][BlockLayout]")
  {
    // `<wbr>` lets a line break inside a word; `<br>` and `<wbr>` in flow stay inline.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px }",
      u8R"html(<p>xxxx<wbr>xxxx<wbr>xx</p><p style="white-space: nowrap">xx<wbr>xx</p><p><span>xxx<wbr></span>xxxxx</p><p>xxxx<br style="display: block; float: left">xx<wbr style="clear: both; display: block">xxxxxx</p>)html"
      u8R"html(<div style="width: 300px"><div style="float: left; width: 10px; height: 35px"></div>xx<br )html"
      u8R"html(style="float: left">xx<wbr style="clear: both">xx<br style="clear: both">xx</div>)html"));
  }

  TEST_CASE("BlockLayout: first lines match the render tree", "[Layout][BlockLayout]")
  {
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"p { width: 95px } p::first-line { font-size: 20px; letter-spacing: 2px } "
                   u8".w::first-line { word-spacing: 9px }",
                   u8R"html(<p>xx xxx xx xxxx x xx</p><p class=w>x <span id=s>xx x</span> xx x xx</p>)html"
                   u8R"html(<p>xx<br>xx xx</p><p class=w>x <span>xx x</span> xx x xx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div::first-line { font-size: 15px; line-height: 30px }",
      u8R"html(<div>xx <div>yy yy</div> zz</div><div><div><p>nested xx</p></div>after</div>)html"
      u8R"html(<div style="width: 60px">xx <span style="font-size: 30px">x</span> xx xx</div><ul><li>xx xx</li></ul>)html"
      u8R"html(<div style="display: inline-block">xx<br>xx</div><div><span style="display: inline-block">ib</span> x</div>)html"));
  }

  TEST_CASE("BlockLayout: first letters match the render tree", "[Layout][BlockLayout]")
  {
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px } p::first-letter { font-size: 20px; padding: 2px; margin-right: 3px } .u { "
      u8"text-transform: uppercase } .u::first-letter { text-transform: none } .r::first-letter { position: "
      u8"relative; left: 9px }",
      u8R"html(<p>xx xxx xx xxxx</p><p>"(x)" xx xx</p><p><span id=s>xx</span> xx</p><p>x</p>)html"
      u8R"html(<p> <em>xxx</em></p><div><p>nested xx</p></div><p><img style="width: 5px; height: 5px">xx</p>)html"
      u8R"html(<p class=u>ab cd</p><p class=r>xx xx</p><p><span style="display: inline-block">ib</span> xx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px } p::first-letter { float: left; font-size: 30px; line-height: 1 }"
      u8" .t::first-letter { text-transform: uppercase } .c { text-transform: capitalize }"
      u8" li::first-letter { color: red; font-size: 15px } .g::first-line { font-size: 15px }",
      u8R"html(<p>xx xxx xx xxxx xx xxx</p><p class=t>ab cd</p><p class="c">ab cd</p><ul><li>xx xx</li><li style="list-style-position: inside">xx</li></ul><p dir=rtl>xx xxx xx</p><p class=g>xx xxx xx xxxx</p>)html"));
    CAPTURE(4);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px; line-height: 12px } .a::first-letter { initial-letter: 2 } .b::first-letter { "
      u8"initial-letter: 3 2 } .c::first-letter { initial-letter: 2 1 }",
      u8R"html(<p class=a>xx xxx xx xxxx xx xxx</p><p class=b>xx xxx xx xxxx xx xxx xx</p>)html"
      u8R"html(<p class=c>xx xxx xx xxxx xx</p><p class=a dir=rtl>xx xxx xx xxxx</p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div::first-letter { font-size: 25px; padding-left: 3px } div::before { content: 'yy ' }",
      u8R"html(<div>xx xx</div><div style="display: inline-block">ib xx</div>)html"
      u8R"html(<div style="display: flex">flex</div><table><tr><td><div>cell</div></td></tr></table>)html"
      u8R"html(<div><div style="display: flex">x</div>after</div>)html"));
    // A block with a first letter of its own takes it, rather than its container.
    CAPTURE(5);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div::first-letter { font-size: 25px; padding-left: 3px }", u8"<div><div>inner</div>outer</div>"));
  }

  TEST_CASE("BlockLayout: text wrapping and hanging punctuation match the render tree",
            "[Layout][BlockLayout]")
  {
    // Balanced, pretty and stable wrapping, the white space longhands, hanging punctuation, emphasis marks,
    // decoration offsets and text box edges.
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-wrap: balance">xx xxx xx xxxx xx xxx xx x</p><p style="text-wrap: pretty">xx xxx xx xxxx xx xxx xx x</p>)html"
      u8R"html(<p style="text-wrap: stable">xx xxx xx xxxx xx</p><p style="text-wrap-mode: nowrap">xx xxx xx xxxx</p>)html"
      u8R"html(<p style="white-space-collapse: preserve; text-wrap-mode: wrap">xx  xxx  xx  xxxx</p>)html"
      u8R"html(<p style="white-space-collapse: preserve-spaces">xx  xxx
xx</p><p style="white-space-collapse: break-spaces">xx  xxx   xx    xxxx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="hanging-punctuation: first">"xx xxx xx xxxx"</p><p style="hanging-punctuation: last">"xx xxx xx xxxx."</p>)html"
      u8R"html(<p style="hanging-punctuation: allow-end; text-align: right">xx xxx, xx xxx, xx.</p>)html"
      u8R"html(<p style="hanging-punctuation: force-end">xx xxx. xx xxx. xx.</p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-emphasis: filled circle">xx xxx xx</p><p style="text-emphasis: open dot; text-emphasis-position: under right">xx xxx xx</p>)html"
      u8R"html(<p style="text-decoration: underline; text-underline-offset: 6px; text-decoration-thickness: 4px">xx xxx</p>)html"
      u8R"html(<p style="text-decoration: underline; text-underline-position: under">xx xxx</p>)html"
      u8R"html(<p style="text-spacing-trim: trim-start">xx xxx</p><p style="text-autospace: no-autospace">xx xxx</p>)html"
      u8R"html(<p style="text-indent: 5px; text-align: justify; text-justify: inter-word">xx xxx xx xxxx xx</p>)html"
      u8R"html(<p style="line-height: 25px; text-box-edge: cap alphabetic">xx xxx</p>)html"));
  }

  TEST_CASE("BlockLayout: text overflow matches the render tree", "[Layout][BlockLayout]")
  {
    // Text cut off where it overflows its line, for an ellipsis or a string of its own.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }",
      u8R"html(<p>xx xxx xx xxxx</p><p>xx <span id=s style="padding: 2px">xxx xx</span> xxxx</p><p dir=rtl>xx xxx xx xxxx</p>)html"
      u8R"html(<p style="text-overflow: '--'">xx xxx xx xxxx</p><p>xxx</p>)html"));
  }

  TEST_CASE("BlockLayout: line clamps match the render tree", "[Layout][BlockLayout][css-overflow-4]")
  {
    // A block clamped to its first lines ends with them, through the blocks in it and past those with
    // independent formatting contexts; `max-lines` alone lets the rest overflow.
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px; line-clamp: 2 }",
      u8R"html(<p>xx xxx xx xxxx xx xxx</p><p>xx</p><div style="line-clamp: 3; width: 55px"><p style="line-clamp: none">xx xxx xx</p><p style="line-clamp: none">xx xxx xx</p></div>)html"
      u8R"html(<p style="line-clamp: 1 '--'">xx xxx xx</p><div style="line-clamp: 2; width: 55px">xx xxx<div>xx xxx xx</div>after</div>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { width: 55px }",
      u8R"html(<div style="max-lines: 2">xx xxx xx xxxx xx</div><div style="line-clamp: 2"><div style="display: )html"
      u8R"html(flow-root">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div style="line-clamp: 2"><div style="overflow: hidden">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div style="line-clamp: 2"><div style="container-type: inline-size">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div style="line-clamp: 3"><div style="line-clamp: 1">xx xxx</div><p>xx xxx xx xxxx</p></div>)html"
      u8R"html(<div style="max-lines: 1"><p style="continue: discard">xx xxx xx</p><p>xx xxx</p></div>)html"
      u8R"html(<div style="line-clamp: 1"><p>xx xxx</p></div><p>xx xxx xx</p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { width: 55px } .c { line-clamp: 2; position: relative }",
      u8R"html(<div class=c><div style="float: left">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="position: absolute">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="contain: layout">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="contain: paint">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="display: grid"><div>xx xxx xx</div></div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="display: grid">xx xxx xx</div>xx xxx xx</div>)html"));
  }

  TEST_CASE("BlockLayout: line clamps count the lines of nested blocks",
            "[Layout][BlockLayout][css-overflow-4]")
  {
    // The lines of the paragraph in the section count towards the clamp, which leaves two for the paragraph
    // after it; the render tree loses them and shows three there (see KNOWN-ISSUES.md).
    ResolverFixture fixture {AhemDocument(
      u8"div { width: 55px }",
      u8R"html(<div style="line-clamp: 3"><section><p>xx</p></section><p>xx xxx xx xxxx xx</p></div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x60\n"
             u8"    body at (0,10) size 800x40\n"
             u8"      div at (0,0) size 55x40\n"
             u8"        section at (0,0) size 55x10\n"
             u8"          p at (0,0) size 55x10\n"
             u8"            line at (0,0) size 55x10\n"
             u8"              \"xx\" at (0,0) size 20x10\n"
             u8"        p at (0,20) size 55x20\n"
             u8"          line at (0,0) size 55x10\n"
             u8"            \"xx\" at (0,0) size 20x10\n"
             u8"          line at (0,10) size 55x10\n"
             u8"            \"xxx\" at (0,10) size 30x10\n");
  }

  TEST_CASE("BlockLayout: text box trimming matches the render tree", "[Layout][BlockLayout][css-inline-3]")
  {
    // A block's first and last formatted lines are trimmed to their text's edges, through the blocks they're
    // in, unless border or padding comes between, but not inside inline blocks; trimming the last line inside
    // a block lays its container out again.
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px; line-height: 30px; margin: 0 } .s { text-box-trim: trim-start } .e { "
      u8"text-box-trim: trim-end } .b { text-box: trim-both cap alphabetic }",
      u8R"html(<p class=s>xx xxx xx</p><p class=e>xx xxx xx</p><p class=b>xx xxx xx</p>)html"
      u8R"html(<div class=b style="line-height: 30px"><p>xx xxx</p><p>xx xxx</p></div><div class=s style="line-height: 30px; width: 55px">xx <span style="display: inline-block">ib xx</span></div>)html"
      u8R"html(<p class=b style="text-box-edge: ex">xx</p><p style="text-box: trim-both text">xx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { width: 55px; line-height: 30px } p { margin: 0 } .b { text-box: trim-both cap alphabetic }",
      u8R"html(<div class=b><p style="padding-top: 3px">xx</p><p style="border-bottom: 2px solid">xx</p></div>)html"
      u8R"html(<div class=b><p></p><div><p>xx xxx</p></div><p>xx</p><div></div></div>)html"
      u8R"html(<div class=b>xx <span><div>block</div></span> yy</div>)html"
      u8R"html(<div class=b><p>xx</p><p>xx <span style="float: left; width: 10px; height: 25px"></span>xx</p></div>)html"
      u8R"html(<div class=b><span style="display: inline-block">ib<br>ib</span></div>)html"
      u8R"html(<div class=b><div class=b>xx</div><p>yy</p></div><div class=b style="padding-top: 2px">xx</div>)html"
      u8R"html(<div style="text-box-trim: trim-start"><div style="text-box-trim: trim-end">xx<br>xx</div></div>)html"
      u8R"html(<div style="text-box-trim: trim-end"><p>xx</p><p style="text-box-trim: trim-start">xx<br>xx</p></div>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { height: 60px; line-height: 30px; text-box: trim-both cap alphabetic } p { margin: 0 }",
      u8R"html(<div style="writing-mode: vertical-rl">xx xxx</div><div style="writing-mode: vertical-lr">xx xxx</div>)html"
      u8R"html(<div style="writing-mode: sideways-lr">xx xxx</div><div style="writing-mode: vertical-rl"><p>xx</p><p>yy</p></div>)html"
      u8R"html(<p style="text-box: trim-both ideographic; line-height: 30px">xx</p><p style="text-box: trim-both cap; line-height: 30px">xx</p>)html"));
  }

  TEST_CASE("BlockLayout: text box trimming keeps the first line trimmed when a block ends the last",
            "[Layout][BlockLayout][css-inline-3]")
  {
    // The first line's start and the end of the block on the last line are trimmed; the render tree, laying
    // the block out again for the last line, leaves the first untrimmed (see KNOWN-ISSUES.md).
    ResolverFixture fixture {
      AhemDocument(u8"div { width: 55px; line-height: 30px } .b { text-box: trim-both cap alphabetic }",
                   u8R"html(<div class=b>xx<span><div>block</div></span></div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x38\n"
             u8"    body at (0,0) size 800x38\n"
             u8"      div at (0,0) size 55x38\n"
             u8"        line at (0,0) size 55x20\n"
             u8"          \"xx\" at (0,0) size 20x10\n"
             u8"          span at (20,0) size 0x10\n"
             u8"        line at (0,20) size 55x18\n"
             u8"          span at (0,20) size 55x18\n"
             u8"        line at (0,38) size 55x0\n"
             u8"          span at (0,38) size 0x0\n"
             u8"        div at (0,20) size 55x18\n"
             u8"          line at (0,0) size 55x18\n"
             u8"            \"block\" at (0,10) size 50x10\n");
  }

  TEST_CASE("BlockLayout: inline boxes match the render tree", "[Layout][BlockLayout]")
  {
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"span { padding: 0 5px; border: 2px solid; margin: 0 3px }",
                   u8R"html(<div>aa <span id=a>bb cc</span> dd</div>)html"
                   u8R"html(<div style="width: 60px">aa <span id=b>bb cc dd ee</span> ff</div>)html"
                   u8R"html(<div>x<span id=c><span id=d style="padding: 4px">yy</span></span>z</div>)html"
                   u8R"html(<div>x<span id=e style="padding: 10%"></span></div>)html"));
  }

  TEST_CASE("BlockLayout: anonymous blocks match the render tree", "[Layout][BlockLayout]")
  {
    // Text next to blocks is wrapped in anonymous blocks, and white space between blocks is dropped.
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"div div { margin: 5px 0 }",
                   u8R"html(<div>xx <div>yy</div> zz <span>ww</span> <div>vv</div></div>)html"
                   u8R"html(<div>
  <div>x</div>
  <div>y</div>
</div>)html"
                   u8R"html(<div><span></span></div><div style="margin-top: 7px">z</div>)html"));
  }

  TEST_CASE("BlockLayout: floats match the render tree", "[Layout][BlockLayout][css2:floats]")
  {
    // Left and right floats among blocks, with text flowing around them, and floats that no longer fit
    // beside each other dropping below.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".l { float: left } .r { float: right } section { width: 200px; margin-bottom: 30px }",
      u8R"html(<section><div class=l style="width: 50px; height: 30px"></div>
<div class=r style="width: 40px; height: 45px"></div>
<div style="height: 10px"></div>
<p style="margin: 0">xxx xx xxxx x xxxxx xx xxx xxxx xx x xxx xxxxxx</p></section>)html"
      u8R"html(<section><div class=l style="width: 120px; height: 10px"></div><div class=l style="width: 120px; height: 10px">)html"
      u8R"html(</div><div class=r style="width: 30px; height: 5px; margin: 3px 4px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: floats shrink to fit their content as the render tree's do",
            "[Layout][BlockLayout][css2:float-width]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; display: flow-root } .l { float: left; padding: 2px; border: 1px solid }",
      u8R"html(<section><div class=l>xx xxx</div></section>)html"
      u8R"html(<section><div class=l>xxxx xx xxxxxxxx xx xxxx xxxxx xx xxx xxxx</div></section>)html"
      u8R"html(<section><div class=l><div style="width: 70px; height: 5px"></div><div>xx xx</div></div></section>)html"
      u8R"html(<section><div class=l style="max-width: 50px">xx xxx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: floats side by side add up in a float's width as the render tree's do",
            "[Layout][BlockLayout][css2:float-width]")
  {
    // Floats in a row add up on each side until a box clears them or a block box comes below them; a block
    // formatting context root sits beside them, with the floats taking the place of its positive margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; display: flow-root; margin-bottom: 10px } .f { float: left; border: 1px "
      u8"solid }"
      u8" .a { float: left; width: 30px; height: 10px } .b { float: left; width: 40px; height: 5px }"
      u8" .r { float: right; width: 20px; height: 10px } .bfc { display: flow-root }",
      u8R"html(<section><div class=f><div class=a></div><div class=b></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=r></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=b style="clear: left"></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=b></div><div style="width: 50px; height: 5px"></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=bfc>xxxx</div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=bfc style="margin-left: 10px">xxxx</div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=bfc style="margin-left: 50px">xxxx</div></div></section>)html"
      u8R"html(<section><div class=f><div class=r></div><div class=bfc style="margin-left: -5px">xx</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: relatively positioned boxes match the render tree",
            "[Layout][BlockLayout][css-position-3:relpos-insets]")
  {
    // Left wins over right and top over bottom; a percentage top of an auto-height containing block doesn't
    // apply, so bottom does.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; margin-bottom: 10px } div { height: 10px; position: relative }",
      u8R"html(<section><div style="left: 10px; top: 5px"></div><div style="right: 20px; bottom: 3px"></div>)html"
      u8R"html(<div style="left: 10%; right: 50px; top: 50%; bottom: 4px"></div></section>)html"
      u8R"html(<section style="height: 100px"><div style="top: 10%; left: -5px"></div></section>)html"
      u8R"html(<section><div style="float: left; width: 30px; left: 15px"></div>xx</section>)html"
      u8R"html(<section>xx <span id=rel style="position: relative; left: 7px; top: -2px">yy <b>zz</b></span> ww</section>)html"));
  }

  TEST_CASE("BlockLayout: what's in a relatively positioned inline box moves with it",
            "[Layout][BlockLayout][css-position-3:relpos-insets]")
  {
    // The blocks in it too, with their own offsets.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 100px; height: 60px } div { height: 10px }",
      u8R"html(<section>x <span id=a style="position: relative; left: 10%; top: 3px">y<div id=b></div>)html"
      u8R"html(<b id=c style="position: relative; right: 5px">z<div id=d style="position: relative; )html"
      u8R"html(left: 2px; bottom: 1px"></div></b></span></section>)html"));
    // And floats, and absolutely positioned boxes left where they'd be in flow, whatever contains them. (The
    // render tree doesn't move the floats, nor fixed boxes.)
    ResolverFixture fixture {AhemDocument(
      u8"section { width: 100px } b { width: 5px; height: 5px } .a { position: absolute } "
      u8".f { position: fixed }",
      u8R"html(<section>x<span style="position: relative; left: 10%; top: 3px"><b style="float: left"></b>y)html"
      u8R"html(<b class=a></b><b class=f></b><i style="position: relative; left: 2px"><b class=a></b>)html"
      u8R"html(<b class=f></b></i></span></section>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    CHECK(dump.ends_with(u8R"(          "y" at (25,3) size 10x10
          i at (37,3) size 0x10
        b at (10,3) size 5x5
        b at (35,3) size 5x5
        b at (35,3) size 5x5
        b at (37,3) size 5x5
        b at (37,3) size 5x5
)"));
  }

  TEST_CASE("BlockLayout: a sticky inline box moves the blocks and floats in it",
            "[Layout][BlockLayout][css-position-3:stickypos-insets]")
  {
    // And the absolutely positioned boxes it contains, but not those it doesn't.
    ResolverFixture fixture {AhemDocument(
      u8"section { width: 300px; height: 60px } b { width: 5px; height: 5px } div { height: 10px }",
      u8R"html(<section><span style="position: sticky; top: 50px">x<b style="float: right"></b><div></div>)html"
      u8R"html(<b style="position: absolute"></b><b style="position: fixed"></b></span></section>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    ApplyStickyPositions(fragments);
    CHECK(DumpFragmentTree(fragments, tree).ends_with(u8R"(          "x" at (0,40) size 10x10
        line at (0,10) size 300x10
          span at (0,50) size 300x10
        line at (0,20) size 300x0
          span at (0,60) size 0x0
        b at (295,40) size 5x5
        div at (0,50) size 300x10
        b at (0,60) size 5x5
        b at (0,20) size 5x5
)"));
  }

  TEST_CASE("BlockLayout: sticky boxes match the render tree",
            "[Layout][BlockLayout][css-position-3:stickypos-insets]")
  {
    // Each inset keeps the box inside the viewport, or its scroll container's content box, as far as its
    // containing block lets it (less its margins); a percentage inset is of the scrollport, and when the box
    // doesn't fit between left and right, right gives way.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; height: 60px; margin-bottom: 10px } div { height: 10px }"
      u8" .s { position: sticky } p { margin: 0; height: 20px }",
      u8R"html(<section><div id=j class=s style="top: 30px; height: 30px"><div id=k class=s style="top: 35px; width: 20px"></div></div></section>)html"
      u8R"html(<section><div id=a class=s style="top: 100px"></div></section>)html"
      u8R"html(<section><div id=b class=s style="top: 50%"></div></section>)html"
      u8R"html(<section style="height: 30px"><div id=c class=s style="top: 260px; margin-bottom: 5px"></div></section>)html"
      u8R"html(<section><p></p><div id=d class=s style="bottom: 450px"></div></section>)html"
      u8R"html(<section><div id=e class=s style="width: 50px; left: 100px"></div>)html"
      u8R"html(<div id=f class=s style="width: 50px; margin-left: auto; right: 700px"></div>)html"
      u8R"html(<div id=g class=s style="width: 150px; left: 400px; right: 400px"></div></section>)html"
      u8R"html(<section style="overflow: hidden; padding: 5px; height: 50px"><div id=h class=s style="top: 10px"></div>)html"
      u8R"html(<article style="height: 25px"><div id=i class=s style="top: 30px"></div></article></section>)html"));
    // A sticky inline box moves with what's in it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; height: 60px }",
      u8R"html(<section>xx <span id=l style="position: sticky; left: 100px">yy <b id=m>zz</b></span> ww</section>)html"
      u8R"html(<section>xx <span id=n style="position: sticky; top: 150px">yy <img id=o width=10 height=10 style="background: red"></span></section>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes match the render tree",
            "[Layout][BlockLayout][css2:abs-non-replaced-width][css2:abs-non-replaced-height]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { position: relative; width: 200px; height: 40px; border: 3px solid; padding: 5px;"
      u8" margin-bottom: 10px } .a { position: absolute }",
      // Insets from the padding box, with auto widths and heights from the content or between the insets.
      u8R"html(<section><div class=a style="left: 10px; top: 20px">xx xx</div></section>)html"
      u8R"html(<section><div class=a style="right: 10px; bottom: 20px; padding: 2px">xxx</div></section>)html"
      u8R"html(<section><div class=a style="left: 10px; right: 30px; top: 5%; bottom: 10%"></div></section>)html"
      u8R"html(<section><div class=a style="left: 0; right: 0; width: 50px; margin: 0 auto; top: 0; bottom: 0; height: 20px; margin-top: auto; margin-bottom: auto"></div></section>)html"
      u8R"html(<section><div class=a style="left: 0; right: 0; width: 300px; margin: 0 auto; height: 5px"></div></section>)html"
      u8R"html(<section><div class=a style="left: 10px; width: 50%; max-width: 60px; min-height: 30px; margin: 4px">xx</div></section>)html"
      u8R"html(<section><div class=a style="left: 10px; right: 10px; top: 0; bottom: 0; max-height: 20px; margin: 3px"></div></section>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { position: relative; width: 200px; height: 60px; border: 3px solid; padding: 5px;"
      u8" margin-bottom: 10px } .a { position: absolute }",
      // Static positions: below the content so far and the margins after it.
      u8R"html(<section><div style="height: 10px; margin-bottom: 15px"></div><div class=a style="margin: 2px">xx</div>)html"
      u8R"html(<div style="margin-top: 5px; height: 5px"></div><div class=a style="left: 30px">yy</div></section>)html"
      // Nested: a positioned box contains the absolutely positioned ones in it; a fixed one goes in the view.
      u8R"html(<section><div class=a style="left: 20px; top: 20px; width: 100px; height: 50px; border: 2px solid">)html"
      u8R"html(<div class=a style="right: 0; bottom: 0; width: 10px; height: 10px"></div>)html"
      u8R"html(<div style="position: fixed; right: 5px; top: 5px; width: 10px; height: 10px"></div></div></section>)html"
      // No positioned ancestor: the initial containing block.
      u8R"html(<div><div class=a style="left: 400px; top: 300px; width: 10px; height: 10px"></div></div>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes in inline content match the render tree",
            "[Layout][BlockLayout][css2:abs-non-replaced-width]")
  {
    // Their static positions are where they'd sit on the line: after the text before them, or for a box that
    // was block-level, under the line it would have broken.
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"section { position: relative; width: 150px; margin-bottom: 10px }"
                   u8" .a { position: absolute; width: 10px; height: 10px }",
                   u8R"html(<section>xx <span class=a></span>yy</section>)html"
                   u8R"html(<section><div class=a style="display: block"></div>xx yy</section>)html"
                   u8R"html(<section>xx <div class=a style="display: block"></div>yy</section>)html"
                   u8R"html(<section>xx <b>yy <i class=a style="top: 0"></i>zz</b></section>)html"));
  }

  TEST_CASE("BlockLayout: containing blocks of absolutely positioned and fixed boxes match the render tree",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // Boxes with transforms, perspective, filters or containment contain fixed boxes too, as do those that
    // say they'll have one; one that says it'll be positioned contains only absolutely positioned ones.
    auto property = GENERATE(
      as<utf8_string> {}, u8"", u8"position: relative", u8"transform: translate(1px)", u8"translate: 1px",
      u8"rotate: 10deg", u8"scale: 2", u8"offset-path: path('M0 0h9')", u8"perspective: 100px",
      u8"transform-style: preserve-3d", u8"filter: opacity(50%)", u8"backdrop-filter: opacity(50%)",
      u8"contain: layout", u8"contain: paint", u8"contain: size", u8"content-visibility: auto",
      u8"will-change: transform", u8"will-change: perspective", u8"will-change: filter",
      u8"will-change: backdrop-filter", u8"will-change: contain", u8"will-change: position",
      u8"will-change: opacity", u8"opacity: .5", u8"container-type: size; width: 80px; height: 40px");
    CAPTURE(property);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 100px; height: 50px; margin: 5px; border: 2px solid; padding: 3px } "
      u8"b { right: 0; bottom: 10%; width: 50%; height: 10px } .a { position: absolute } "
      u8".f { position: fixed }",
      u8"<section><div style=\"" + property + u8"\">x<b class=a></b><b class=f></b></div></section>"));
  }

  TEST_CASE("BlockLayout: the root element contains fixed boxes only by its transforms and containment",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // Not by its filters.
    // @see https://drafts.csswg.org/filter-effects-1/#FilterProperty
    auto property = GENERATE(as<utf8_string> {}, u8"filter: opacity(50%)", u8"backdrop-filter: opacity(50%)",
                             u8"will-change: filter", u8"translate: 1px", u8"contain: layout");
    CAPTURE(property);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { height: 100px; margin: 20px } b { right: 0; bottom: 0; width: 50%; height: 10px } "
      u8".a { position: absolute } .f { position: fixed } html { "
        + property + u8" }",
      u8"<b class=a></b><b class=f></b>"));
  }

  TEST_CASE("BlockLayout: filtered inline boxes contain absolutely positioned and fixed boxes",
            "[Layout][BlockLayout][filter-effects-1:FilterProperty]")
  {
    // Unlike transformed ones, as transforms don't apply to inline boxes. (The render tree misplaces what
    // they contain.)
    for (auto [property, contains] :
         {Pair {u8"filter: opacity(50%)", true}, Pair {u8"backdrop-filter: opacity(50%)", true},
          Pair {u8"will-change: filter", true}, Pair {u8"translate: 1px", false},
          Pair {u8"perspective: 9px", false}, Pair {u8"will-change: transform", false},
          Pair {u8"contain: layout", false}})
    {
      INFO(css::tests::ToNarrow(property));
      ResolverFixture fixture {AhemDocument(
        u8"b { left: 0; top: 0; width: 5px; height: 5px } .a { position: absolute } .f { position: fixed }",
        utf8_string(u8"xx <span style=\"") + property
          + u8"\">yy<b id=a class=a></b><b id=f class=f></b></span>")};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      auto dump = DumpFragmentTree(fragments, tree);
      CHECK(dump.contains(contains ? u8"b#a at (30,0)" : u8"b#a at (0,0)"));
      CHECK(dump.contains(contains ? u8"b#f at (30,0)" : u8"b#f at (0,0)"));
    }
  }

  TEST_CASE(
    "BlockLayout: positioned inline boxes contain absolutely positioned boxes as the render tree's do",
    "[Layout][BlockLayout][css2:containing-block-details]")
  {
    // The containing block runs from the first fragment's start padding edge to the last's end padding edge;
    // a fixed box skips the inline box. A box at its static position moves with a relatively positioned
    // inline box containing it (the render tree also adds that box's borders, so this one has none).
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; margin-bottom: 10px } .a { position: absolute; width: 10px; height: 10px }"
      u8" .r { position: relative; padding: 2px 4px; border: 3px solid; border-left-width: 5px }",
      u8R"html(<section>xx <span id=p class=r>yy <b id=q class=a style="left: 5px; top: 4px"></b> zz</span></section>)html"
      u8R"html(<section>xx <span id=r class=r>yy<b id=s class=a style="right: 0; bottom: 0"></b></span></section>)html"
      u8R"html(<section>xx <span id=t class=r>yy <i id=u class=a style="width: 50%; left: 10%; top: 1px"></i>zz</span> ww</section>)html"
      u8R"html(<section style="width: 120px">aa <span id=v class=r>bb cc dd ee ff)html"
      u8R"html(<b id=w class=a style="width: auto; height: auto; left: 0; right: 0; top: 0; bottom: 0"></b></span></section>)html"
      u8R"html(<section>xx <span id=x class=r>yy <b id=y class=a style="position: fixed; left: 20px; top: 30px"></b></span></section>)html"
      u8R"html(<section>xx <span id=z style="position: relative; left: 7px; top: 3px">yy <em>zz <b id=aa class=a></b></em></span></section>)html"));
    // Right to left, it runs from the first fragment's right padding edge to the last's left one.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 120px; direction: rtl } .a { position: absolute; left: 0; right: 0; top: 0; "
      u8"bottom: 0 }",
      u8R"html(<section>aa <span id=ab style="position: relative; border: 2px solid">bb cc dd ee ff<b id=ac class=a></b></span></section>)html"));
  }

  TEST_CASE("BlockLayout: inline-blocks match the render tree",
            "[Layout][BlockLayout][css2:inlineblock-width]")
  {
    // An inline-block shrinks to fit and sits on its line by its last line's baseline, or its bottom margin
    // edge if it has no line or its overflow isn't visible.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 150px; margin-bottom: 10px } .ib { display: inline-block; border: 1px solid; "
      u8"padding: 2px }",
      u8R"html(<section>xx <span class=ib>yy yy</span> zz</section>)html"
      u8R"html(<section>xx <span class=ib style="width: 40px; height: 30px; margin: 3px auto 5px"></span> zz</section>)html"
      u8R"html(<section>x <span class=ib>yy<br>yy yy</span> z <span class=ib style="font-size: 20px">w</span></section>)html"
      u8R"html(<section>xx <span class=ib style="overflow: hidden">yy<br>yy</span> zz</section>)html"
      u8R"html(<section>xx <span class=ib><div>aa</div><div style="margin-bottom: 4px">bb</div></span> zz</section>)html"
      u8R"html(<section>xx <span class=ib><div style="height: 12px; overflow: hidden; margin-bottom: 2px"></div></span></section>)html"
      u8R"html(<section>xxxx xxxx <span class=ib style="width: 100px">yy</span> <span id=s>zz</span></section>)html"
      u8R"html(<section><div style="float: left"><span class=ib>yyy</span> <span class=ib>yy yy</span></div></section>)html"
      u8R"html(<section>xx <span class=ib>yy <b style="float: right; width: 15px">f</b>yy</span></section>)html"));
  }

  TEST_CASE("BlockLayout: images match the render tree",
            "[Layout][BlockLayout][css2:inline-replaced-width][css2:inline-replaced-height]")
  {
    // An image takes its natural size, or keeps its aspect ratio when given one dimension; on a line it sits
    // on the baseline by its bottom margin edge.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { position: relative; width: 200px; )html"
      u8R"html(margin-bottom: 10px }</style>)html"
      u8R"html(<section>xx <img id=natural src="file:///image.png"> yy</section>)html"
      u8R"html(<section>xx <img src="file:///image.png" style="width: 40px"> <img src="file:///image.png" )html"
      u8R"html(style="height: 24px"> <img src="file:///image.png" style="width: 30px; height: 10px"></section>)html"
      u8R"html(<section><img src="file:///image.png" style="display: block; width: 25%; margin: 0 auto; )html"
      u8R"html(border: 2px solid; padding: 3px"></section>)html"
      u8R"html(<section>x <img src="file:///image.png" style="height: 17.5px; margin-bottom: 0.25px"> y</section>)html"
      u8R"html(<section><img src="file:///image.png" style="float: right; width: 20px; margin: 4px">)html"
      u8R"html(xx xx xx xx xx xx xx xx xx xx xx xx xx xx xx</section>)html"
      u8R"html(<section>xx <img src="file:///image.png" style="width: 50px; max-width: 16px"></section>)html"
      u8R"html(<section style="display: flow-root"><div style="float: left; width: 50px; height: 20px"></div>)html"
      u8R"html(<img src="file:///image.png" style="display: block; width: 60px"></section>)html"
      u8R"html(<section>x <img srcset="file:///image.png 2x"> <img srcset="file:///image.png 0.5x"> y</section>)html"
      u8R"html(<section style="height: 40px"><img src="file:///image.png" style="position: absolute; )html"
      u8R"html(right: 5px; bottom: 5px; height: 20px"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"natural")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE(
    "BlockLayout: SVG images",
    "[Layout][BlockLayout][css2:inline-replaced-width][css2:inline-replaced-height][svg:SizingSVGInCSS]")
  {
    // Checks the border boxes of the elements in @p body, showing SVGImageFiles.hpp's images, that have a
    // `rect` attribute.
    auto check = [](utf8_stringview body)
    {
      CAPTURE(utf8_string(body));
      LoaderFixture loader;
      web::tests::AddSVGImageFiles(loader.Strategy);
      auto markup = utf8_string(
        u8"<style>body { margin: 0 } .z { height: 0 } .z img { display: block } .w { display: table } "
        u8"b { display: block; line-height: 0 } .both::before { content: url(file:///both.svg); display: "
        u8"block } "
        u8".width::before { content: url(file:///width.svg); display: block } "
        u8".height::before { content: url(file:///height.svg); display: block } "
        u8".widthRatio::before { content: url(file:///widthRatio.svg); display: block }</style>");
      markup += body;
      PageInFrameFixture fixture(krys::move(markup), SizeI(800, 600));
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
      auto count = 0;
      for (const auto &[element, rect] : BlockLayoutElementRects(*fixture.Document))
      {
        if (auto expected = element->GetAttribute(u8"rect"))
        {
          CAPTURE(element->GetAttribute(u8"src").value_or(DOMString {}));
          CHECK(DOMString(rect) == *expected);
          ++count;
        }
      }
      CHECK(count > 0);
    };

    SECTION("natural sizes")
    {
      // As Chrome's. Only one with nothing but a ratio stretches.
      check(u8R"html(<div class=z><img rect="0 0 800 400" src="file:///ratio.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 100 100" src="file:///both.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 100 150" src="file:///width.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 40" src="file:///height.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 100 50" src="file:///widthRatio.svg" style="">)html"
            u8R"html(</div><div class=z><img rect="0 0 300 150" src="file:///none.svg" style="">)html"
            u8R"html(</div>)html");
      check(u8R"html(<div class=z><img rect="0 0 80 40" src="file:///ratio.svg" style="width:80px">)html"
            u8R"html(</div><div class=z><img rect="0 0 80 80" src="file:///both.svg" )html"
            u8R"html(style="width:80px"></div><div class=z><img rect="0 0 80 150" )html"
            u8R"html(src="file:///width.svg" style="width:80px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 80 40" src="file:///height.svg" style="width:80px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 80 40" src="file:///widthRatio.svg" )html"
            u8R"html(style="width:80px"></div><div class=z><img rect="0 0 80 150" )html"
            u8R"html(src="file:///none.svg" style="width:80px"></div>)html");
      check(u8R"html(<div class=z><img rect="0 0 80 40" src="file:///ratio.svg" style="height:40px">)html"
            u8R"html(</div><div class=z><img rect="0 0 40 40" src="file:///both.svg" )html"
            u8R"html(style="height:40px"></div><div class=z><img rect="0 0 100 40" )html"
            u8R"html(src="file:///width.svg" style="height:40px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 300 40" src="file:///height.svg" style="height:40px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 80 40" src="file:///widthRatio.svg" )html"
            u8R"html(style="height:40px"></div><div class=z><img rect="0 0 300 40" )html"
            u8R"html(src="file:///none.svg" style="height:40px"></div>)html");
      check(u8R"html(<div class=z><img rect="0 0 0 40" src="file:///empty.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 50 50" srcset="file:///both.svg 2x"></div>)html"
            u8R"html(<div class=z><img rect="0 0 150 75" srcset="file:///width.svg 2x" )html"
            u8R"html(style="max-height:75px;width:150px"></div>)html");
    }

    SECTION("minimum and maximum sizes")
    {
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 120 120" )html"
            u8R"html(src="file:///both.svg" style="min-height:120px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 240 120" src="file:///widthRatio.svg" style="min-height:120px">)html"
            u8R"html(</div><div class=z><img rect="0 0 100 150" src="file:///width.svg" )html"
            u8R"html(style="min-height:120px"></div><div class=z><img rect="0 0 300 120" )html"
            u8R"html(src="file:///height.svg" style="min-height:120px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 240 120" src="file:///ratio.svg" style="min-height:120px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 150" src="file:///none.svg" )html"
            u8R"html(style="min-height:120px"></div></div>)html");
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 20 20" )html"
            u8R"html(src="file:///both.svg" style="max-height:20px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 40 20" src="file:///widthRatio.svg" style="max-height:20px">)html"
            u8R"html(</div><div class=z><img rect="0 0 100 20" src="file:///width.svg" )html"
            u8R"html(style="max-height:20px"></div><div class=z><img rect="0 0 300 20" )html"
            u8R"html(src="file:///height.svg" style="max-height:20px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 40 20" src="file:///ratio.svg" style="max-height:20px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 20" src="file:///none.svg" )html"
            u8R"html(style="max-height:20px"></div></div>)html");
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 140 140" )html"
            u8R"html(src="file:///both.svg" style="min-width:140px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 140 70" src="file:///widthRatio.svg" style="min-width:140px">)html"
            u8R"html(</div><div class=z><img rect="0 0 140 150" src="file:///width.svg" )html"
            u8R"html(style="min-width:140px"></div><div class=z><img rect="0 0 300 40" )html"
            u8R"html(src="file:///height.svg" style="min-width:140px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 200 100" src="file:///ratio.svg" style="min-width:140px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 150" src="file:///none.svg" )html"
            u8R"html(style="min-width:140px"></div></div>)html");
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 30 30" )html"
            u8R"html(src="file:///both.svg" style="max-width:30px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 30 15" src="file:///widthRatio.svg" style="max-width:30px">)html"
            u8R"html(</div><div class=z><img rect="0 0 30 150" src="file:///width.svg" )html"
            u8R"html(style="max-width:30px"></div><div class=z><img rect="0 0 30 40" )html"
            u8R"html(src="file:///height.svg" style="max-width:30px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 30 15" src="file:///ratio.svg" style="max-width:30px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 30 150" src="file:///none.svg" )html"
            u8R"html(style="max-width:30px"></div></div>)html");
    }

    SECTION("generated ones")
    {
      check(u8R"html(<div class=w rect="0 0 100 100"><b class="both"></b></div>)html"
            u8R"html(<div class=w rect="0 100 100 150"><b class="width"></b></div>)html"
            u8R"html(<div class=w rect="0 250 300 40"><b class="height"></b></div>)html"
            u8R"html(<div class=w rect="0 290 100 50"><b class="widthRatio"></b></div>)html");
    }
  }

  TEST_CASE("BlockLayout: SVG image markers", "[Layout][BlockLayout][css-lists-3:image-markers]")
  {
    // A bullet, 9px square here, is their default size.
    LoaderFixture loader;
    web::tests::AddSVGImageFiles(loader.Strategy);
    auto check = [&](utf8_string markup, const List<utf8_string> &sizes, bool matchesRenderTree)
    {
      PageInFrameFixture fixture(krys::move(markup), SizeI(800, 600));
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      List<utf8_string> markers;
      auto collect = [&](this auto &self, const BoxFragment &fragment) -> void
      {
        for (const auto &line : fragment.Lines)
        {
          for (const auto &item : line.Items)
          {
            if (item.GeneratingBox && item.GeneratingBox->IsListMarkerBox())
            {
              markers.push_back(BlockLayoutRectText({{}, item.Rect.Size()}));
            }
          }
        }
        for (const auto &child : fragment.Children)
        {
          self(child);
        }
      };
      collect(fragments);
      CHECK(markers == sizes);
      if (matchesRenderTree)
      {
        CheckFragmentsMatchRenderTree(fragments, LayoutPoint {}, tree);
      }
    };
    check(u8R"html(<style>body{margin:0;font:20px/30px 'Liberation Sans'}ul{margin:0 0 4px )html"
          u8R"html(340px}</style><ul><li style="list-style-image:url(file:///both.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///width.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///height.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///widthRatio.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///none.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///both.svg);)html"
          u8R"html(list-style-position:inside">x</li><li style="list-style-image:url(file:///width.sv)html"
          u8R"html(g);list-style-position:inside">x</li><li style="list-style-image:url(file:///heigh)html"
          u8R"html(t.svg);list-style-position:inside">x</li><li style="list-style-image:url(file:///w)html"
          u8R"html(idthRatio.svg);list-style-position:inside">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///none.svg);)html"
          u8R"html(list-style-position:inside">x</li></ul>)html",
          {u8"(0,0) 100x100", u8"(0,0) 100x9", u8"(0,0) 9x40", u8"(0,0) 100x50", u8"(0,0) 9x9",
           u8"(0,0) 100x100", u8"(0,0) 100x9", u8"(0,0) 9x40", u8"(0,0) 100x50", u8"(0,0) 9x9"},
          true);
    // The render tree rounds them, and ignores the URL's view.
    check(u8R"html(<style>body{margin:0;font:20px/30px 'Liberation Sans'}ul{margin:0 0 4px )html"
          u8R"html(340px}</style><ul><li style="list-style-image:url(file:///ratio.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///views.svg#v)">x</li></ul>)html",
          {u8"(0,0) 9x4.5", u8"(0,0) 9x9"}, false);
  }

  TEST_CASE("BlockLayout: images with min and max sizes match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio-size-transfers]")
  {
    // With an auto width and height, each axis's min and max carry to the other through the 8x8 image's
    // ratio, and each axis is clamped on its own, so the ratio may not survive.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 300px } img { display: block; )html"
      u8R"html(margin-bottom: 4px }</style><section><img id=natural src="file:///image.png" style="max-width: 4px">)html"
      u8R"html(<img src="file:///image.png" style="max-height: 4px"><img src="file:///image.png" style="min-width: 20px">)html"
      u8R"html(<img src="file:///image.png" style="min-height: 12px">)html"
      u8R"html(<img src="file:///image.png" style="max-width: 6px; max-height: 2px">)html"
      u8R"html(<img src="file:///image.png" style="min-width: 16px; max-height: 10px">)html"
      u8R"html(<img src="file:///image.png" style="max-width: 4px; min-height: 10px">)html"
      u8R"html(<img src="file:///image.png" style="min-height: 14px; padding: 3px; box-sizing: border-box">)html"
      u8R"html(<img src="file:///image.png" style="max-width: 50%; min-height: 20px"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"natural")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: missing images match the render tree", "[Layout][BlockLayout][html:images]")
  {
    // An image that failed to load is as large as its alternative text or the broken image icon, with some
    // padding; an inline one with an empty alt takes no space.
    LoaderFixture loader;
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 300px; margin-bottom: 10px }</style>)html"
      u8R"html(<section>a <img id=a src="file:///missing.png" alt="Alt text"> b</section>)html"
      u8R"html(<section>a <img id=b src="file:///missing.png"> b</section>)html"
      u8R"html(<section>a <img id=c src="file:///missing.png" alt=""> b</section>)html"
      u8R"html(<section>a <img id=d alt="no source"> b</section>)html"
      u8R"html(<section>a <img id=e src="file:///missing.png" alt="sized" style="width: 50px"> b</section>)html"
      u8R"html(<section><img id=f src="file:///missing.png" alt="" style="display: block"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"b")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->ErrorOccurred());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: list items and their markers match the render tree",
            "[Layout][BlockLayout][css-lists-3:marker-pseudo]")
  {
    // Outside markers hang before the item's content edge, in its first line wherever that is; inside ones
    // start the line. Items are numbered in their list, from its start, by their values.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul, ol { margin: 0 0 5px }",
      u8R"html(<ul><li>xx</li><li style="padding-left: 3px; border-left: 2px solid">xx xx</li></ul>)html"
      u8R"html(<ol><li>a</li><li>b</li><li value=9>c</li><li>d</li></ol>)html"
      u8R"html(<ol start=3 reversed style="list-style-type: upper-roman"><li>a</li><li>b</li></ol>)html"
      u8R"html(<ul style="list-style-position: inside"><li>xx</li><li style="list-style-type: square">yy</li>)html"
      u8R"html(<li style="list-style-type: circle"><div>zz</div></li></ul>)html"
      u8R"html(<ul><li><div style="margin-left: 6px"><p style="margin: 0">nested</p></div></li><li></li>)html"
      u8R"html(<li><div></div><div>after</div></li><li style="list-style-type: '- '">dash</li>)html"
      u8R"html(<li style="list-style-type: none">none</li><li style="line-height: 30px">tall</li></ul>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul, ol { margin: 0 0 5px }",
      u8R"html(<ul><li>outer<ul><li>inner</li></ul></li></ul>)html"
      u8R"html(<ol><li><div style="height: 10px"></div></li><li style="float: left">f</li></ol>)html"));
    // A nested list's first line holds the markers of the items it starts in, each placed from its own
    // item's content edge as if it had a line of its own.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul, ol { margin: 0 0 5px }",
      u8R"html(<ul><li><ul><li>two</li></ul></li></ul>)html"
      u8R"html(<ol><li><ol style="padding-left: 30px; border-left: 3px solid"><li style="padding-left: 4px">)html"
      u8R"html(<ul style="margin-left: 6px"><li>three</li></ul></li></ol></li></ol>)html"
      u8R"html(<section style="padding-left: 50px"><div style="float: left; width: 20px; height: 30px"></div>)html"
      u8R"html(<ul style="padding-left: 10px"><li><ul style="padding-left: 10px"><li>float</li></ul></li></ul></section>)html"));
  }

  TEST_CASE("BlockLayout: tables match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Columns as wide as their cells need, sharing what's left in proportion to what they'd take; rows as
    // high as their highest cell; border spacing around each cell.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table id=a><tr id=r1><td id=c1>xx</td><td id=c2>xxxx xx</td></tr>)html"
      u8R"html(<tr id=r2><td id=c3>x</td><td id=c4></td></tr></table>)html"
      u8R"html(<table id=b style="width: 300px; border: 3px solid; padding: 2px 4px; border-spacing: 5px 3px">)html"
      u8R"html(<tr><td id=b1 style="width: 40px">x</td><td id=b2 style="width: 20%">xx</td><td id=b3>xxx</td>)html"
      u8R"html(<td id=b4>x x x</td></tr></table>)html"
      u8R"html(<table id=c style="margin: 0 auto 4px"><tr><td id=c5 style="padding: 3px 6px">xx xx</td></tr></table>)html"
      u8R"html(<table id=d style="width: 100px"><tr><td id=d1>xxxxxxxxxx xxxx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table cells align their content as the render tree's do",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A row is as high as its specified height, its cells', and what its baseline-aligned cells need
    // above and below its baseline; cells stretch to it, their content aligned by vertical-align.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid }",
      u8R"html(<table><tr id=r1 style="height: 50px"><td id=t1 style="vertical-align: top">x</td>)html"
      u8R"html(<td id=m1 style="vertical-align: middle">x<br>x</td><td id=b1 style="vertical-align: bottom">x</td>)html"
      u8R"html(<td id=s1>x</td></tr>)html"
      u8R"html(<tr><td id=s2 style="vertical-align: baseline; font-size: 30px">x</td>)html"
      u8R"html(<td id=s3 style="vertical-align: baseline; padding-top: 12px">x<br>x</td>)html"
      u8R"html(<td id=s4 style="vertical-align: baseline; height: 70px">x</td>)html"
      u8R"html(<td id=s5 style="vertical-align: baseline"><div id=s6 style="height: 9px"></div></td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table cells spanning columns match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A spanning cell's widths are shared by its columns once the other cells have theirs: its minimum
    // first to auto columns, its maximum in proportion to theirs, its percentage to those without one.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table><tr><td id=a1>x</td><td id=a2 colspan=2>xxxxxxxx xxxxxxxx</td></tr>)html"
      u8R"html(<tr><td id=a3>xx</td><td id=a4>x</td><td id=a5>xxx</td></tr></table>)html"
      u8R"html(<table><tr><td id=b1 style="width: 20px">x</td><td id=b2 style="width: 30px">x</td></tr>)html"
      u8R"html(<tr><td id=b3 colspan=2>xxxxxxxxxxxx</td></tr></table>)html"
      u8R"html(<table style="width: 400px"><tr><td id=c1>xx</td><td id=c2>x</td><td id=c3>xxx</td></tr>)html"
      u8R"html(<tr><td id=c4 colspan=2 style="width: 60%">x</td><td id=c5>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=d1 colspan=3>xx xx</td></tr><tr><td id=d2 colspan=3>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=e1 style="width: 10%">x</td><td id=e2 style="width: 20%">x</td></tr>)html"
      u8R"html(<tr><td id=e3 colspan=2>xxxxxxxxxx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table cells spanning rows match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A cell takes the slots of the rows it spans, so the cells below it start after it. (How rows share what
    // a spanning cell needs, and its baseline, differ from the render tree's: see the next test.)
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table><tr><td id=a1 rowspan=2>x</td><td id=a2>a</td><td id=a3 rowspan=3>b</td></tr>)html"
      u8R"html(<tr><td id=a4>c</td></tr><tr><td id=a5>d</td><td id=a6>e</td></tr></table>)html"
      u8R"html(<table><tbody><tr><td id=d1 rowspan=0>x</td><td id=d2>a</td></tr><tr><td id=d3>b</td></tr></tbody>)html"
      u8R"html(<tbody><tr><td id=d4>c</td><td id=d5>d</td></tr></tbody></table>)html"
      u8R"html(<table><tr><td id=e1 rowspan=2 colspan=2>xx</td><td id=e2>a</td></tr>)html"
      u8R"html(<tr><td id=e3>b</td></tr><tr><td id=e4>c</td><td id=e5>d</td><td id=e6>e</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: rows share what a cell spanning them needs as other browsers' do",
            "[Layout][BlockLayout][css2:tables]")
  {
    // What more a spanning cell needs goes to the rows in proportion to their heights (#a), only to those
    // without a fixed height (#b), to the last if they're all empty (#c), or to the later rows starting
    // spanning cells of their own, equally (#d); shorter spans share first. A spanning cell aligns to its
    // first row's baseline, which the row's height then takes with its cells' descents below it (#e). (The
    // render tree gives it all to the last row, and raises the first row to the baseline only after laying
    // out the rows below it, so that it loses their descents.)
    // @see https://github.com/w3c/csswg-drafts/issues/4418
    ResolverFixture fixture {AhemDocument(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      u8R"html(<table id=a><tr><td rowspan=2>x<br>x<br>x<br>x<br>x<br>x</td><td>x</td></tr>)html"
      u8R"html(<tr><td>x<br>x</td></tr></table>)html"
      u8R"html(<table id=b><tr style="height: 10px"><td rowspan=2>x<br>x<br>x<br>x<br>x</td><td>x</td></tr>)html"
      u8R"html(<tr><td>x</td></tr></table>)html"
      u8R"html(<table id=c><tr><td rowspan=2>x<br>x</td></tr><tr></tr></table>)html"
      u8R"html(<table id=d><tr><td rowspan=3>x<br>x<br>x<br>x<br>x<br>x</td><td>x</td></tr>)html"
      u8R"html(<tr><td rowspan=2>x</td></tr><tr></tr></table>)html"
      u8R"html(<table id=e><tr><td rowspan=2 style="vertical-align: baseline; font-size: 20px">x</td>)html"
      u8R"html(<td style="vertical-align: baseline">x</td></tr><tr><td>y</td></tr></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x218\n"
             u8"    body at (0,0) size 800x218\n"
             u8"      table#a at (0,0) size 20x60\n"
             u8"        tbody at (0,0) size 20x60\n"
             u8"          tr at (0,0) size 20x20\n"
             u8"            td at (0,0) size 10x60\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"                br at (10,20) size 0x10\n"
             u8"              line at (0,30) size 10x10\n"
             u8"                \"x\" at (0,30) size 10x10\n"
             u8"                br at (10,30) size 0x10\n"
             u8"              line at (0,40) size 10x10\n"
             u8"                \"x\" at (0,40) size 10x10\n"
             u8"                br at (10,40) size 0x10\n"
             u8"              line at (0,50) size 10x10\n"
             u8"                \"x\" at (0,50) size 10x10\n"
             u8"            td at (10,0) size 10x20\n"
             u8"              line at (0,5) size 10x10\n"
             u8"                \"x\" at (0,5) size 10x10\n"
             u8"          tr at (0,20) size 20x40\n"
             u8"            td at (10,0) size 10x40\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"      table#b at (0,60) size 20x50\n"
             u8"        tbody at (0,0) size 20x50\n"
             u8"          tr at (0,0) size 20x10\n"
             u8"            td at (0,0) size 10x50\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"                br at (10,20) size 0x10\n"
             u8"              line at (0,30) size 10x10\n"
             u8"                \"x\" at (0,30) size 10x10\n"
             u8"                br at (10,30) size 0x10\n"
             u8"              line at (0,40) size 10x10\n"
             u8"                \"x\" at (0,40) size 10x10\n"
             u8"            td at (10,0) size 10x10\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"          tr at (0,10) size 20x40\n"
             u8"            td at (10,0) size 10x40\n"
             u8"              line at (0,15) size 10x10\n"
             u8"                \"x\" at (0,15) size 10x10\n"
             u8"      table#c at (0,110) size 10x20\n"
             u8"        tbody at (0,0) size 10x20\n"
             u8"          tr at (0,0) size 10x0\n"
             u8"            td at (0,0) size 10x20\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"          tr at (0,0) size 10x20\n"
             u8"      table#d at (0,130) size 20x60\n"
             u8"        tbody at (0,0) size 20x60\n"
             u8"          tr at (0,0) size 20x10\n"
             u8"            td at (0,0) size 10x60\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"                br at (10,20) size 0x10\n"
             u8"              line at (0,30) size 10x10\n"
             u8"                \"x\" at (0,30) size 10x10\n"
             u8"                br at (10,30) size 0x10\n"
             u8"              line at (0,40) size 10x10\n"
             u8"                \"x\" at (0,40) size 10x10\n"
             u8"                br at (10,40) size 0x10\n"
             u8"              line at (0,50) size 10x10\n"
             u8"                \"x\" at (0,50) size 10x10\n"
             u8"            td at (10,0) size 10x10\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"          tr at (0,10) size 20x40\n"
             u8"            td at (10,0) size 10x50\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"          tr at (0,50) size 20x10\n"
             u8"      table#e at (0,190) size 30x28\n"
             u8"        tbody at (0,0) size 30x28\n"
             u8"          tr at (0,0) size 30x18\n"
             u8"            td at (0,0) size 20x28\n"
             u8"              line at (0,0) size 20x20\n"
             u8"                \"x\" at (0,0) size 20x20\n"
             u8"            td at (20,0) size 10x18\n"
             u8"              line at (0,8) size 10x10\n"
             u8"                \"x\" at (0,8) size 10x10\n"
             u8"          tr at (0,18) size 30x10\n"
             u8"            td at (20,0) size 10x10\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"y\" at (0,0) size 10x10\n");
  }

  TEST_CASE("BlockLayout: tables with collapsed borders match the render tree",
            "[Layout][BlockLayout][css2:collapsing-borders]")
  {
    // Neighbouring cells share the border that wins between them, each taking half; the table takes half of
    // the widest at its edges and has no padding or spacing.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { border-collapse: collapse; margin-bottom: 4px; padding: 7px } td { border: 1px solid }",
      u8R"html(<table id=a style="border: 3px solid"><tr><td id=a1>x</td><td id=a2 style="border-right-width: 5px">xx</td>)html"
      u8R"html(<td id=a3>x</td></tr><tr><td id=a4 style="border-top: 4px solid">xxx</td><td id=a5>x</td>)html"
      u8R"html(<td id=a6 style="border-width: 6px">x</td></tr></table>)html"
      u8R"html(<table id=b style="width: 200px; border: 2px solid"><tr><td id=b1 style="width: 50px">x</td>)html"
      u8R"html(<td id=b2>x</td></tr></table>)html"
      u8R"html(<div id=c style="display: table; border-collapse: collapse; width: 150px; border: 4px solid">)html"
      u8R"html(<div id=c1 style="display: table-cell; border: 2px solid">x</div></div>)html"));
  }

  TEST_CASE("BlockLayout: border conflicts resolve as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-borders]")
  {
    // Hidden borders suppress the others, none loses, then the wider border wins; rows' and row groups'
    // borders compete at their cells' edges, and the table's at its own.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { border-collapse: collapse; margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table style="border: 2px solid"><tr><td id=a1 style="border-right-style: hidden">x</td>)html"
      u8R"html(<td id=a2 style="border-left: 8px solid">x</td><td id=a3 style="border: none">x</td></tr>)html"
      u8R"html(<tr style="border: 5px solid"><td id=a4>x</td><td id=a5>x</td><td id=a6>x</td></tr></table>)html"
      u8R"html(<table style="border: 1px solid"><thead style="border-bottom: 6px solid"><tr><td id=b1>x</td></tr></thead>)html"
      u8R"html(<tbody style="border: 3px solid"><tr><td id=b2>x</td></tr><tr><td id=b3>x</td></tr></tbody></table>)html"
      u8R"html(<table style="border: 9px hidden"><tr><td id=c1 style="border-width: 4px">x</td></tr></table>)html"
      u8R"html(<table><tr><td id=d1 rowspan=2 style="border-width: 3px">x</td><td id=d2 colspan=2>xx</td></tr>)html"
      u8R"html(<tr><td id=d3 style="border-width: 5px">x</td><td id=d4>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: a cell spanning rows meets the bottom border of the last of them",
            "[Layout][BlockLayout][css2:collapsing-borders]")
  {
    // Its bottom edge is on its last row's bottom, so that row's border competes there, winning as the
    // wider; its first row's, wider still, doesn't. (The render tree takes its first row's.)
    ResolverFixture fixture {AhemDocument(
      u8"table { border-collapse: collapse } td { border: 1px solid; padding: 0 }",
      u8R"html(<table><tr style="border-bottom: 10px solid"><td id=a rowspan=2 style="vertical-align: bottom">x</td><td id=b>x</td></tr>)html"
      u8R"html(<tr style="border-bottom: 2px solid"><td id=c>x</td></tr></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x33\n"
             u8"    body at (0,0) size 800x33\n"
             u8"      table at (0,0) size 23x33\n"
             u8"        tbody at (0,0) size 22x32\n"
             u8"          tr at (0,0) size 22x16\n"
             u8"            td#a at (0,0) size 11x32\n"
             u8"              line at (1,21) size 10x10\n"
             u8"                \"x\" at (1,21) size 10x10\n"
             u8"            td#b at (11,0) size 11x16\n"
             u8"              line at (1,1) size 10x10\n"
             u8"                \"x\" at (1,1) size 10x10\n"
             u8"          tr at (0,16) size 22x16\n"
             u8"            td#c at (11,0) size 11x16\n"
             u8"              line at (1,5) size 10x10\n"
             u8"                \"x\" at (1,5) size 10x10\n");
  }

  TEST_CASE("BlockLayout: table captions match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Captions go above or below the table box, as wide as the table, which is at least as wide as they need.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table id=a style="border: 3px solid"><caption id=a1>xx xx</caption><tr><td id=a2>xxxx</td></tr>)html"
      u8R"html(<caption id=a3 style="caption-side: bottom; margin: 2px 5px; padding: 1px">x</caption></table>)html"
      u8R"html(<table id=b><caption id=b1>xxxxxxxxxxxx</caption><tr><td id=b2>x</td><td id=b3>x</td></tr></table>)html"
      u8R"html(<table id=c style="border-collapse: collapse; border: 4px solid"><caption id=c1 style="width: 40px; margin: 0 auto">)html"
      u8R"html(x</caption><tr><td id=c2>xxxxxx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: relatively positioned table parts",
            "[Layout][BlockLayout][css-position-3:relpos-insets]")
  {
    // A caption, row group, row or cell is offset with what's in it, percentages being of the table's
    // content box, and leaves the rest where it is. (The render tree doesn't offset rows and row groups.)
    ResolverFixture fixture {AhemDocument(
      u8"table { border-spacing: 0; width: 100px; height: 60px } td, caption { padding: 0 }",
      u8R"html(<table><caption style="position: relative; left: 10%; top: 3px">c</caption>)html"
      u8R"html(<tbody style="position: relative; left: 1px; top: 2px">)html"
      u8R"html(<tr style="position: relative; left: 5%; top: 10%"><td>a</td>)html"
      u8R"html(<td style="position: relative; right: 10%; bottom: 5px">b</td></tr>)html"
      u8R"html(<tr><td>d</td><td style="position: sticky; top: 5px">e</td></tr></tbody></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
            .ends_with(u8R"(      table at (0,0) size 100x70
        caption at (10,3) size 100x10
          line at (0,0) size 100x10
            "c" at (45,0) size 10x10
        tbody at (1,12) size 100x60
          tr at (5,6) size 100x30
            td at (0,0) size 50x30
              line at (0,10) size 50x10
                "a" at (0,10) size 10x10
            td at (40,-5) size 50x30
              line at (0,10) size 50x10
                "b" at (0,10) size 10x10
          tr at (0,30) size 100x30
            td at (0,0) size 50x30
              line at (0,10) size 50x10
                "d" at (0,10) size 10x10
            td at (50,0) size 50x30
              line at (0,10) size 50x10
                "e" at (0,10) size 10x10
)"));
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes in stretched table cells match the render tree",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // They're placed in the cell as its row stretches it, or where its vertical alignment moves what they're
    // in.
    auto align = GENERATE(as<utf8_string> {}, u8"top", u8"middle", u8"bottom", u8"baseline");
    auto writingMode = GENERATE(as<utf8_string> {}, u8"horizontal-tb", u8"vertical-rl");
    CAPTURE(align, writingMode);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { width: 50px; border: 2px solid; padding: 3px 4px 5px 6px } .t { position: relative; "
      u8"vertical-align: "
        + align + u8"; writing-mode: " + writingMode
        + u8" } b { position: absolute; width: 5px; height: 5px }",
      u8R"html(<table style="height: 100px"><tr><td class=t>a<b id=a></b><div>x<b id=b></b></div>)html"
      u8R"html(<b id=c style="bottom: 0; right: 0"></b><b id=d style="top: 50%; left: 50%; height: 25%"></b>)html"
      u8R"html(<b id=e style="top: 0; bottom: 0; height: auto"></b><td style="font-size: 40px">y</table>)html"));
  }

  TEST_CASE("BlockLayout: what overflows a table is scrolled to as the render tree's is",
            "[Layout][BlockLayout][css-overflow-3:scrollable]")
  {
    // From its cells and captions, unless they clip it, and the absolutely positioned boxes it or a cell
    // contains.
    using Case = Pair<utf8_string, utf8_string>;
    auto [part, content] = GENERATE(values<Case>({{u8"p", u8"<td><div></div>"},
                                                  {u8"td", u8"<td><div></div>"},
                                                  {u8"td.h", u8"<td class=h><div></div>"},
                                                  {u8"p", u8"<caption><div></div></caption><td>"},
                                                  {u8"table", u8"<td>x<b></b>"},
                                                  {u8"td", u8"<td>x<b></b>"},
                                                  {u8"p", u8"<td>x<b></b>"},
                                                  {u8"td.o", u8"<td class=o>x"}}));
    CAPTURE(part, content);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { overflow: auto; width: 60px; height: 60px; margin: 5px } table { table-layout: fixed; "
      u8"width: 30px } div { width: 90px; height: 70px } td, caption { padding: 0 } .h { overflow: hidden } "
      u8".o { left: 70px } b { position: absolute; left: 80px; top: 20px; width: 9px; height: 50px } "
        + part + u8" { position: relative; }",
      u8"<section><table>" + content + u8"</table><p style='margin: 0; width: 100%'>y</p></section>"));
  }

  TEST_CASE("BlockLayout: what overflows rows is scrolled to",
            "[Layout][BlockLayout][css-overflow-3:scrollable]")
  {
    // The render tree doesn't have rows and row groups contain absolutely positioned boxes.
    auto part = GENERATE(as<utf8_string> {}, u8"tbody", u8"tr");
    CAPTURE(part);
    ResolverFixture fixture {AhemDocument(
      u8"section { overflow: auto; width: 60px; height: 60px } td { padding: 0 } table { border-spacing: 0 } "
      u8"b { position: absolute; left: 80px; top: 20px; width: 9px; height: 50px } "
        + part + u8" { position: relative; left: 3px; top: 4px }",
      u8"<section id=a><table><tr><td>x<b></b></table></section>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *scroller = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"a"));
    REQUIRE(scroller);
    CHECK(scroller->ScrollableOverflow == LayoutRect(0_lu, 0_lu, 92_lu, 74_lu));
  }

  TEST_CASE("BlockLayout: table parts contain absolutely positioned boxes",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // A row's or row group's containing block is its own box; a table's has its captions in it, but not its
    // borders.
    using Case = Pair<utf8_string, utf8_string>;
    auto [part, expected] = GENERATE(values<Case>({{u8"table", u8"b#b at (-20,-30) size 35x45"},
                                                   {u8"tbody", u8"b#b at (-20,-20) size 35x35"},
                                                   {u8"tr", u8"b#b at (-20,0) size 35x10"},
                                                   {u8"td", u8"b#b at (0,0) size 10x10"}}));
    auto property =
      GENERATE(as<utf8_string> {}, u8"position: relative", u8"translate: 1px", u8"will-change: transform");
    CAPTURE(part, property);
    ResolverFixture fixture {
      AhemDocument(u8"table { border-spacing: 5px; border: 3px solid } td, caption { padding: 0 } "
                   u8"b { position: absolute; inset: 0 } "
                     + part + u8" { " + property + u8" }",
                   u8"<table><caption>c</caption><tr><td>a<td>d<tr><td>f<td>g<b id=b></b></table>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.contains(expected));
  }

  TEST_CASE("BlockLayout: table columns match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Columns and column groups spanning one column ask for their widths, and give them to their cells with
    // auto widths; in the collapsing border model their borders compete with their cells'.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<table><col style="width: 60px"><col span=2 style="width: 30px"><col style="width: 20%">)html"
      u8R"html(<tr><td id=a1>x</td><td id=a2>x</td><td id=a3>x</td><td id=a4>x</td></tr></table>)html"
      u8R"html(<table><colgroup style="width: 50px"><col><col style="width: 25px"></colgroup><colgroup span=2></colgroup>)html"
      u8R"html(<tr><td id=b1>x</td><td id=b2>x</td><td id=b3>x</td><td id=b4 style="width: 10px">x</td></tr>)html"
      u8R"html(<tr><td id=b5 colspan=2>xxxxxxxxxxxx</td><td id=b6>x</td><td id=b7>x</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><colgroup style="border: 5px solid"><col><col style="border-left: 7px solid">)html"
      u8R"html(</colgroup><col style="border: 3px solid"><tr><td id=c1>x</td><td id=c2>x</td><td id=c3>x</td></tr>)html"
      u8R"html(<tr><td id=c4>x</td><td id=c5>x</td><td id=c6>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table parts outside tables match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A run of table parts outside a table, and the white space between them, gets an anonymous table, or an
    // inline table in an inline box.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".c { display: table-cell; border: 1px solid; padding: 2px } .r { display: table-row }",
      u8R"html(<div>before <div id=a1 class=c>xx</div> <div id=a2 class=c>x x</div> after)html"
      u8R"html(<div id=a3 class=r><div id=a4 class=c>row</div></div></div>)html"
      u8R"html(<div><div id=b1 style="display: table-row-group"><div id=b2 class=c>group</div></div>)html"
      u8R"html(<div id=b3 style="display: table-caption">caption</div><div id=b4>block</div></div>)html"
      u8R"html(<div>x <span id=s>y <span id=c1 class=c>in</span><span id=c2 class=c>line</span> z</span></div>)html"
      u8R"html(<div style="display: table"><div id=d1 style="display: table-row-group"><div id=d2 class=r>)html"
      u8R"html(<div id=d3 class=c>a</div></div><div id=d4 style="display: table-row-group"><div id=d5 class=r>)html"
      u8R"html(<div id=d6 class=c>nested</div></div></div></div></div>)html"
      u8R"html(<div style="display: table"><div id=e1 class=r><div id=e2 class=c>b</div><div id=e3 class=r>)html"
      u8R"html(<div id=e4 class=c>inner</div></div><div id=e5 style="display: table-caption">cap</div></div></div>)html"));
  }

  TEST_CASE("BlockLayout: inline and floated tables match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // An inline table sits on its line by its first row's baseline; a floated one shrinks to fit too, and
    // text flows around it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid }",
      u8R"html(<div>xx <table id=a style="display: inline-table"><tr><td id=a1>x</td><td id=a2>x<br>x</td></tr>)html"
      u8R"html(</table> xx <span id=s style="display: inline-table; border: 2px solid"><span id=s1 )html"
      u8R"html(style="display: table-cell; padding: 3px">yy</span></span> zz</div>)html"
      u8R"html(<div><table id=b style="float: left; margin: 0 auto"><tr><td id=b1>float</td></tr></table>)html"
      u8R"html(<table id=c style="float: right; border-collapse: collapse; border: 3px solid"><tr><td id=c1>x</td></tr></table>)html"
      u8R"html(text beside the floats</div>)html"
      u8R"html(<div>x<table id=d style="display: inline-table"><tr><td id=d1></td></tr></table>x</div>)html"));
  }

  TEST_CASE("BlockLayout: fixed table layouts match the render tree",
            "[Layout][BlockLayout][css2:fixed-table-layout]")
  {
    // Columns take their widths from their columns or the first row's cells, whatever the cells' content;
    // auto columns share what's left, and the rest grow to fill the table's width.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { table-layout: fixed; margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<table style="width: 300px"><tr><td id=a1 style="width: 50px">xxxxxxxxxxxx</td><td id=a2>x</td>)html"
      u8R"html(<td id=a3 style="width: 20%">x</td><td id=a4>xx xx</td></tr><tr><td id=a5 style="width: 200px">x</td>)html"
      u8R"html(<td id=a6>x</td><td id=a7>x</td><td id=a8>x</td></tr></table>)html"
      u8R"html(<table style="width: 200px"><col style="width: 30px"><col span=2 style="width: 25px"><col style="width: 10%">)html"
      u8R"html(<col style="width: 40px"><tr><td id=b1 colspan=2>x</td><td id=b2>x</td><td id=b3 style="width: 90px">x</td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table style="width: 150px; border-collapse: collapse; border: 3px solid"><tr><td id=c1 style="width: 30px">x</td>)html"
      u8R"html(<td id=c2 style="width: 40px">x</td></tr></table>)html"
      u8R"html(<table style="width: 100px"><tr><td id=d1 style="width: 80px">x</td><td id=d2 style="width: 70px">x</td></tr></table>)html"
      u8R"html(<table style="width: 120px"><caption id=e1>caption</caption><tr><td id=e2 colspan=3>x</td></tr>)html"
      u8R"html(<tr><td id=e3>x</td><td id=e4>x</td><td id=e5>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: right-to-left tables match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Columns run from the right, and collapsed borders' start and end sides are the boxes' right and left.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { margin-bottom: 4px; direction: rtl }",
      u8R"html(<table style="border-spacing: 3px"><tr><td id=a1>x</td><td id=a2 colspan=2>xxx</td></tr>)html"
      u8R"html(<tr><td id=a3 rowspan=2>xx</td><td id=a4>x</td><td id=a5>xxxx</td></tr><tr><td id=a6>x</td><td id=a7>x</td>)html"
      u8R"html(</tr></table><table style="border-collapse: collapse; border: 5px solid; border-left-width: 9px">)html"
      u8R"html(<tr><td id=b1 style="border-right: 7px solid">x</td><td id=b2 style="border-left: 4px solid">xx</td>)html"
      u8R"html(<td id=b3 style="border-right: 3px double">x</td></tr><tr><td id=b4>x</td><td id=b5 colspan=2>x</td></tr>)html"
      u8R"html(</table><table style="width: 200px; table-layout: fixed"><tr><td id=c1 style="width: 50px">x</td>)html"
      u8R"html(<td id=c2>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: collapsed table rows match the render tree",
            "[Layout][BlockLayout][css2:dynamic-effects]")
  {
    // A row with visibility: collapse takes no height or spacing.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { margin-bottom: 4px; border-spacing: 3px }",
      u8R"html(<table><tr><td id=a1>x</td><td id=a2>xx</td></tr><tr id=a3 style="visibility: collapse"><td id=a4>x<br>x</td>)html"
      u8R"html(<td id=a5>xxxx</td></tr><tr><td id=a6>x</td><td id=a7>x</td></tr></table>)html"
      u8R"html(<table style="height: 100px"><tr style="visibility: collapse"><td id=b1>x</td></tr><tr><td id=b2>x</td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table><tbody id=c1 style="visibility: collapse"><tr><td id=c2>x</td></tr></tbody><tr><td id=c3>x</td></tr>)html"
      u8R"html(</table>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned tables match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // An absolutely positioned table is as wide as in flow, as high as its rows, and placed by its insets.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { position: absolute; border: 2px solid }",
      u8R"html(<div style="position: relative; width: 400px; height: 300px; padding: 5px">)html"
      u8R"html(<table id=a style="left: 10px; top: 20px"><tr><td id=a1>xx xx</td><td id=a2>x</td></tr></table>)html"
      u8R"html(<table id=b style="right: 15px; bottom: 5px; margin: 3px"><tr><td id=b1>xxx</td></tr></table>)html"
      u8R"html(<table id=c style="left: 0; right: 0; top: 50px; bottom: 0; width: 100px; margin: auto"><tr><td id=c1>x</td>)html"
      u8R"html(</tr></table>)html"
      u8R"html(<table id=d style="left: 0; right: 0; top: 100px"><tr><td id=d1>xxxx</td></tr></table>)html"
      u8R"html(<p id=e1>x</p><table id=e><caption id=e2>caption</caption><tr><td id=e3 style="width: 300px">x</td></tr>)html"
      u8R"html(</table><table id=f style="top: 150px; left: 20px; width: 50%; height: 60px; border-collapse: collapse">)html"
      u8R"html(<tr><td id=f1>x</td><td id=f2>x</td></tr></table></div>)html"));
  }

  TEST_CASE("BlockLayout: tables in cells match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // A table's percentage columns widen it to fit their content at those percentages, but not in a cell,
    // whose own table's columns do.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { margin-bottom: 4px }",
      u8R"html(<table><tr><td id=a1 style="width: 20%">xx</td><td id=a2>xxxxxxxx</td></tr></table>)html"
      u8R"html(<table><tr><td id=b1><table id=b2><tr><td id=b3 style="width: 20%">xx</td><td id=b4>xxxxxxxx</td></tr>)html"
      u8R"html(</table></td><td id=b5>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=c1><div id=c2><table id=c3><tr><td id=c4 style="width: 50%">x</td><td id=c5>xxx</td></tr>)html"
      u8R"html(</table></div></td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table heights match the render tree", "[Layout][BlockLayout][css2:height-layout]")
  {
    // A table's specified height gives its first body's rows the height they don't take: rows with
    // percentages first, then auto rows, then all of them; cells with children of percentage heights are
    // laid out again for them to fill.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<table style="height: 100px; border: 2px solid; padding: 3px"><thead><tr><td id=a1>head</td></tr></thead>)html"
      u8R"html(<tr><td id=a2>x</td></tr><tr style="height: 20px"><td id=a3>x</td></tr><tr><td id=a4>x<br>x</td></tr></table>)html"
      u8R"html(<table style="height: 120px"><tr style="height: 30%"><td id=b1>x</td></tr><tr><td id=b2 style="height: 50%">x</td></tr>)html"
      u8R"html(<tr style="height: 15px"><td id=b3>x</td></tr></table>)html"
      u8R"html(<table style="height: 90px"><tr style="height: 20px"><td id=c1>x</td></tr><tr style="height: 30px"><td id=c2>x</td>)html"
      u8R"html(</tr></table>)html"
      u8R"html(<table style="height: 20px; min-height: 60px"><tr><td id=d1>x</td></tr></table>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<div style="display: table; height: 50px; padding: 5px; border: 1px solid"><div id=e1 style="display: table-cell">x</div></div>)html"
      u8R"html(<table id=f style="height: 30px"></table>)html"
      u8R"html(<table style="height: 80px"><tr><td id=g1><div id=g2 style="height: 50%; border: 1px solid; box-sizing: border-box"></div></td>)html"
      u8R"html(<td id=g3 style="vertical-align: baseline">x</td></tr></table>)html"
      u8R"html(<table><tr><td id=h1 style="height: 60px"><div id=h2 style="height: 50%; border: 1px solid; box-sizing: border-box"></div>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=i1 style="height: 50px">x <img id=i2 src="file:///image.png" style="height: 50%"></td>)html"
      u8R"html(<td id=i3 style="height: 40px">x <span><img id=i4 src="file:///image.png" style="height: 100%"></span></td></tr>)html"
      u8R"html(</table><table style="height: 80px"><tr><td id=j1>x <img id=j2 src="file:///image.png" style="height: 25%">)html"
      u8R"html(<div id=j3>block</div></td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table percentage heights match the render tree",
            "[Layout][BlockLayout][css2:height-layout]")
  {
    // A table's percentage height resolves against its containing block's height wherever a block's would: a
    // fixed height through anonymous blocks, a cell's in a table with a height, a positioned box's from its
    // insets, an inline-block's or a float's; and with none, it takes its content's height.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px; border: 1px solid } td { border: 1px solid }",
      u8R"html(<table><tr><td style="height: 100px">x</td><td id=a1><table id=a2 style="height: 50%"><tr><td>x</td></tr></table>)html"
      u8R"html(</td></tr></table>)html"
      u8R"html(<div style="display: inline-block; height: 60px; width: 50px"><table id=b style="height: 50%"><tr><td>x</td></tr>)html"
      u8R"html(</table></div>)html"
      u8R"html(<div style="float: left; height: 60px; width: 50px"><table id=c style="height: 50%"><tr><td>x</td></tr></table></div>)html"
      u8R"html(<div style="position: fixed; height: 60px; top: 400px; width: 50px"><table id=d style="height: 50%"><tr><td>x</td>)html"
      u8R"html(</tr></table></div>)html"
      u8R"html(<div style="height: 80px">text<table id=e style="height: 50%"><tr><td>x</td></tr></table>more</div>)html"
      u8R"html(<div style="height: 80px"><div><table id=f style="min-height: 50%"><tr><td>x</td></tr></table></div></div>)html"
      u8R"html(<div style="height: 80px"><div style="height: 50%"><table id=g style="height: 50%"><tr><td>x</td></tr></table>)html"
      u8R"html(</div></div>)html"
      u8R"html(<div style="height: 80px"><table id=h style="height: 50%; max-height: 10%"><tr><td>x<br>x</td></tr></table></div>)html"
      u8R"html(<div style="display: table; height: 80px"><div style="display: table-cell"><table id=i style="height: 50%"><tr>)html"
      u8R"html(<td>x</td></tr></table></div></div>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px; border: 1px solid } td { border: 1px solid }",
      u8R"html(<table style="height: 100px"><tr><td id=j1><table id=j2 style="height: 50%"><tr><td>x</td></tr></table></td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table><tr><td id=k1 style="height: 80px"><table id=k2 style="height: 50%"><tr><td>x</td></tr></table></td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<div style="height: 100px"><div><table id=l style="height: 50%"><tr><td>x</td></tr></table></div></div>)html"
      u8R"html(<div style="position: absolute; top: 300px; bottom: 100px; left: 400px"><table id=m style="height: 50%"><tr>)html"
      u8R"html(<td>x</td></tr></table></div>)html"
      u8R"html(<div style="height: 60px"><span><table id=n style="height: 50%"><tr><td>x</td></tr></table></span></div>)html"
      u8R"html(<table style="height: 90px"><tr><td><div><table id=o style="height: 50%"><tr><td>x</td></tr></table></div></td>)html"
      u8R"html(</tr></table>)html"));
  }

  TEST_CASE("BlockLayout: quirks mode table cells match the render tree", "[Layout][BlockLayout][quirks]")
  {
    // In quirks mode, a cell's specified height includes its borders and padding, and a replaced box's
    // percentage height is of the cell's whole height; it's of a block's between them, if that has one.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<style>table { margin-bottom: 4px } td { border: 1px solid } img { width: 10px }</style>)html"
      u8R"html(<table><tr><td id=a1 style="height: 50px">x <img id=a3 src="file:///image.png" )html"
      u8R"html(style="height: 50%"></td></tr></table>)html"
      u8R"html(<table style="height: 60px"><tr><td id=c1><img id=c3 src="file:///image.png" )html"
      u8R"html(style="height: 50%"></td></tr></table>)html"
      u8R"html(<table><tr><td id=d1><img id=d3 src="file:///image.png" style="height: 50%"></td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table><tr><td id=e1 style="height: 50px"><div id=e2><div id=e3 style="height: 50%; border: 1px solid">)html"
      u8R"html(</div></div></td></tr></table>)html"
      u8R"html(<table><tr><td id=f1 style="height: 40px"><div id=f2 style="height: 30px"><div><img id=f3 )html"
      u8R"html(src="file:///image.png" style="height: 50%"></div></div></td></tr></table>)html");
  }

  TEST_CASE("BlockLayout: table cells' minimum and maximum widths",
            "[Layout][BlockLayout][css-tables-3:computing-cell-measures]")
  {
    // They limit how wide a cell's content makes its column, a maximum the content's minimum too, and a
    // minimum wins over a maximum. Percentages have nothing to resolve against.
    using Case = Pair<utf8_string, utf8_string>;
    auto [table, expected] = GENERATE(values<Case>(
      {{u8"<table><tr><td style='min-width: 50px'>a<td>b", u8"50x10 10x10"},
       {u8"<table><tr><td style='max-width: 15px'>aaa a<td>b", u8"15x20 10x20"},
       {u8"<table><tr><td style='min-width: 20px; max-width: 15px'>aaa<td>b", u8"20x10 10x10"},
       {u8"<table><tr><td style='width: 100px; max-width: 15px'>a<td>b", u8"15x10 10x10"},
       {u8"<table><tr><td style='width: 10px; min-width: 40px'>a<td>b", u8"40x10 10x10"},
       {u8"<table><tr><td style='min-width: 50%'>a<td>b", u8"10x10 10x10"},
       {u8"<table><tr><td style='min-width: 50px; padding: 0 5px'>a<td>b", u8"60x10 10x10"},
       {u8"<table><tr><td style='min-width: 50px; padding: 0 5px; box-sizing: border-box'>a<td>b",
        u8"50x10 10x10"},
       {u8"<table><tr><td colspan=2 style='min-width: 60px'>a<tr><td>b<td>c", u8"60x10 30x10 30x10"},
       // Keywords.
       {u8"<table style='width: 1px'><tr><td style='min-width: max-content'>a a<td>b", u8"30x10 10x10"},
       {u8"<table><tr><td style='max-width: min-content'>aa a<td>b", u8"20x20 10x20"},
       {u8"<table><tr><td style='width: 90px; max-width: min-content'>aa a<td>b", u8"20x20 10x20"},
       {u8"<table><tr><td style='width: min-content'>aa a<td>b", u8"20x20 10x20"},
       {u8"<table style='width: 1px'><tr><td style='width: max-content'>aa a<td>b", u8"40x10 10x10"},
       // A vertical cell's are its physical ones.
       {u8"<table><tr><td class=v style='min-width: 50px'>a<td>b", u8"50x10 10x10"},
       {u8"<table><tr><td class=v style='max-width: 5px'>aa<td>b", u8"5x20 10x20"},
       // A maximum percentage limits a percentage.
       {u8"<table style='width: 100px'><tr><td style='width: 50%; max-width: 20%'>a<td>b", u8"20x10 80x10"},
       // In a fixed table layout, they limit the width a cell asks for.
       {u8"<table class=f><tr><td style='width: 60px; max-width: 30px'>a<td>b", u8"30x10 70x10"},
       {u8"<table class=f><tr><td style='width: 10px; min-width: 40px'>a<td>b", u8"40x10 60x10"},
       {u8"<table class=f><tr><td class=v style='width: 30px; height: 40px'>a<td>b", u8"30x40 70x40"}}));
    CAPTURE(table);
    CHECK(BlockLayoutCellSizes(
            AhemDocument(u8"table { border-spacing: 0 } td { padding: 0 } .v { writing-mode: vertical-rl } "
                         u8".f { table-layout: fixed; width: 100px }",
                         table + u8"</table>"))
          == expected);
  }

  TEST_CASE("BlockLayout: table columns' minimum and maximum widths",
            "[Layout][BlockLayout][css-tables-3:computing-cell-measures]")
  {
    // A column's minimum width counts whatever its cells', its maximum limits its width, and both do for each
    // column a column element spans; a column group's only if it has no columns.
    using Case = Pair<utf8_string, utf8_string>;
    auto [table, expected] = GENERATE(values<Case>(
      {{u8"<table><col style='min-width: 50px'><tr><td>a<td>b", u8"50x10 10x10"},
       {u8"<table><col span=2 style='min-width: 50px'><tr><td>a<td>b<td>c", u8"50x10 50x10 10x10"},
       {u8"<table><col style='width: 100px; max-width: 30px'><tr><td>a<td>b", u8"30x10 10x10"},
       {u8"<table><col style='width: 10px; min-width: 40px'><tr><td>a<td>b", u8"40x10 10x10"},
       {u8"<table><col style='width: 100px; max-width: 0'><tr><td>a<td>b", u8"10x10 10x10"},
       {u8"<table><colgroup style='min-width: 50px'><col></colgroup><tr><td>a<td>b", u8"10x10 10x10"},
       {u8"<table><colgroup span=2 style='min-width: 50px'></colgroup><tr><td>a<td>b", u8"50x10 50x10"},
       {u8"<table style='width: 100px'><col style='width: 50%; max-width: 20%'><tr><td>a<td>b",
        u8"20x10 80x10"},
       {u8"<table class=f><col style='width: 60px; max-width: 30px'><tr><td>a<td>b", u8"30x10 70x10"},
       // So do their widths, wider than their cells'.
       {u8"<table><col span=2 style='width: 40px'><tr><td style='width: 10px'>a<td>b<td>c",
        u8"40x10 40x10 10x10"},
       {u8"<table style='width: 200px'><col span=2 style='width: 25%'><tr><td style='width: "
        u8"10px'>a<td>b<td>c",
        u8"50x10 50x10 100x10"},
       // Columns no cell ends between ask for theirs together.
       {u8"<table><col style='width: 30px'><col style='width: 40px'><tr><td colspan=2 style='width: 10px'>a",
        u8"70x10"},
       {u8"<table><col style='min-width: 30px'><col style='min-width: 40px'><tr><td colspan=2>a", u8"70x10"},
       {u8"<table><col style='width: 30px'><col><tr><td colspan=2>a", u8"30x10"},
       {u8"<table style='width: 100px'><col style='width: 20%'><col style='width: 30%'>"
        u8"<tr><td colspan=2>a<td>b",
        u8"50x10 50x10"}}));
    CAPTURE(table);
    CHECK(BlockLayoutCellSizes(AhemDocument(u8"table { border-spacing: 0 } td { padding: 0 } "
                                            u8".f { table-layout: fixed; width: 100px }",
                                            table + u8"</table>"))
          == expected);
  }

  TEST_CASE("BlockLayout: images stick to what's beside them in quirks mode table cells",
            "[Layout][BlockLayout][quirks:the-table-cell-width-calculation-quirk]")
  {
    // Where a cell with an auto width is measured for its minimum, lines don't break beside an `<img>`, but
    // for white space, wbr, and in blocks inside it.
    struct Case
    {
      utf8_string Content;
      utf8_string Quirks;
      utf8_string Standards;
    };

    auto [content, quirks, standards] =
      GENERATE(values<Case>({{u8"<td><img><img><img>", u8"30x10", u8"10x30"},
                             {u8"<td><span><img><img></span>", u8"20x10", u8"10x20"},
                             {u8"<td>a<img>b", u8"30x10", u8"10x10"},
                             {u8"<td><img> <img>", u8"10x20", u8"10x20"},
                             {u8"<td><img><wbr><img><img>", u8"20x20", u8"10x30"},
                             {u8"<td><div><img><img></div>", u8"10x20", u8"10x20"},
                             {u8"<td><input type=image><input type=image>", u8"10x20", u8"10x20"},
                             {u8"<td style='width: 5px'><img><img>", u8"10x20", u8"10x20"},
                             {u8"<td class=g>", u8"300x300", u8"300x300"}}));
    CAPTURE(content);
    auto markup = AhemDocument(
      u8"table { border-spacing: 0; width: 1px; font: 10px/0 Ahem } td { padding: 0; vertical-align: top } "
      u8"img, input { width: 10px; height: 10px; margin: 0; padding: 0; border: 0; vertical-align: top } "
      u8"td.g::before { content: linear-gradient(red, red) linear-gradient(red, red) }",
      u8"<table><tr>" + content + u8"</table>");
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, u8"")) == quirks);
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, LimitedQuirksDoctype)) == standards);
    CHECK(BlockLayoutCellSizes(markup) == standards);
  }

  TEST_CASE("BlockLayout: nowrap cells are as wide as their width in quirks mode",
            "[Layout][BlockLayout][quirks:the-table-cell-nowrap-minimum-width-calculation-quirk]")
  {
    // Within their maximum, and only from their own width.
    struct Case
    {
      utf8_string Table;
      utf8_string Quirks;
      utf8_string Standards;
    };

    auto [table, quirks, standards] = GENERATE(
      values<Case>({{u8"<table><tr><td nowrap style='width: 50px'>a", u8"50x10", u8"10x10"},
                    {u8"<table><tr><th nowrap style='width: 50px; padding: 0 5px'>a", u8"60x10", u8"20x10"},
                    {u8"<table><tr><td nowrap style='width: 50px; max-width: 30px'>a", u8"30x10", u8"10x10"},
                    {u8"<table><tr><td style='width: 50px'>a", u8"10x10", u8"10x10"},
                    {u8"<table><tr><td nowrap style='width: 50%'>a", u8"10x10", u8"10x10"},
                    {u8"<table><col style='width: 50px'><tr><td nowrap>a", u8"10x10", u8"10x10"},
                    {u8"<div style='display: table; width: 1px'><div nowrap style='display: table-cell; "
                     u8"width: 50px'>a</div>"
                     u8"</div>",
                     u8"10x10", u8"10x10"}}));
    CAPTURE(table);
    auto markup =
      AhemDocument(u8"table { border-spacing: 0; width: 1px; font: 10px Ahem } td, th { padding: 0 }", table);
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, u8"")) == quirks);
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, LimitedQuirksDoctype)) == standards);
    CHECK(BlockLayoutCellSizes(markup) == standards);
  }

  TEST_CASE("BlockLayout: a table with nothing in it collapses in quirks mode",
            "[Layout][BlockLayout][quirks:the-collapsing-table-quirk]")
  {
    // Whatever height it has, with no borders, unless it has a row group, a caption or a column.
    using Case = Pair<utf8_string, bool>;
    auto [content, collapses] =
      GENERATE(values<Case>({{u8"<table id=t border=3></table>", true},
                             {u8"<table id=t border=3><colgroup></colgroup></table>", true},
                             {u8"<table id=t border=3><caption></caption></table>", false},
                             {u8"<table id=t border=3><colgroup><col></colgroup></table>", false},
                             {u8"<div id=t style='display: table; border: 3px solid; box-sizing: border-box'>"
                              u8"</div>",
                              false}}));
    auto isQuirks = GENERATE(true, false);
    CAPTURE(content, isQuirks);
    auto markup = AhemDocument(u8"#t { width: 40px; height: 30px }", content);
    ResolverFixture fixture {isQuirks ? WithDoctype(markup, u8"") : markup};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *table = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"t"));
    REQUIRE(table);
    CHECK(table->BorderBoxRect.Size() == LayoutSize(40, collapses && isQuirks ? 0 : 30));
    CHECK(table->PaintsOwnBorders == !(collapses && isQuirks));
  }

  TEST_CASE("BlockLayout: table cells in orthogonal flows match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4:orthogonal-layout]")
  {
    // Their lines are as long as their row is high, their columns as wide as what stacks across them.
    auto table = GENERATE(as<utf8_string> {}, u8"<td class=v style='width: 50px'>a<td>b",
                          u8"<td class=v style='width: 50px; height: 40px'>a<td>b",
                          u8"<td class=v style='height: 20px'>aa bb cc<td>b",
                          u8"<td class=v style='text-align: end'>ab<td style='height: 60px'>b",
                          u8"<td class=v style='text-align: center'>ab<td style='height: 60px'>b",
                          u8"<td class=v><div style='height: 50%'>a</div><td style='height: 60px'>b",
                          u8"<td class=v colspan=2 style='width: 50px'>a<td>b<tr><td>c<td>d<td>e",
                          u8"<td class=v style='vertical-align: middle'>a<td>b<tr><td>cccccc<td>d",
                          u8"<td class=v style='vertical-align: bottom'>a<td>b<tr><td>cccccc<td>d",
                          u8"<td class=v style='width: 50%'>a<td>b",
                          u8"<td class=l>aa bb cc dd<td style='height: 60px'>b",
                          u8"<td class=s style='text-align: end'>ab<td style='height: 60px'>b",
                          u8"<td class=v><img width=10 style='height: 50%'><td style='height: 60px'>b",
                          u8"<td class=v rowspan=2 style='text-align: end'>a<td style='height: 30px'>b"
                          u8"<tr><td style='height: 40px'>c",
                          u8"<td class=v style='min-height: 50px'>a<td>b");
    CAPTURE(table);
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"td { padding: 0 } .v { writing-mode: vertical-rl } .l { writing-mode: vertical-lr } "
                   u8".s { writing-mode: sideways-lr }",
                   u8"<table><tr>" + table + u8"</table>"));
  }

  TEST_CASE("BlockLayout: percentages in a vertical table cell",
            "[Layout][BlockLayout][css-writing-modes-4:orthogonal-layout]")
  {
    // Those of what's in it are of its width, once.
    ResolverFixture fixture {
      AhemDocument(u8"table { border-spacing: 0 } td { padding: 0 } .v { writing-mode: vertical-rl }",
                   u8"<table><tr><td class=v style='width: 60px; vertical-align: top'>"
                   u8"<div id=d style='width: 50%'>a</div>"
                   u8"<td style='height: 40px'>b</table>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.contains(u8"td at (0,0) size 60x40\n"));
    CHECK(dump.contains(u8"div#d at (30,0) size 30x40\n"));
    // Its own height gives its row its share of the table's, as another's does.
    auto cellClass = GENERATE(as<utf8_string> {}, u8"v", u8"h");
    CAPTURE(cellClass);
    CHECK(BlockLayoutCellSizes(AhemDocument(
            u8"table { border-spacing: 0; height: 100px } td { padding: 0 } .v { writing-mode: vertical-rl }",
            u8"<table><tr><td class=" + cellClass + u8" style='height: 30%'>a<td>b<tr><td>c<td>d</table>"))
          == u8"10x30 10x30 10x70 10x70");
  }

  TEST_CASE("BlockLayout: form controls fill table cells with percentage heights",
            "[Layout][BlockLayout][css-tables-3]")
  {
    // As replaced and scrolling boxes do; a fieldset doesn't.
    auto content =
      GENERATE(as<utf8_string> {}, u8"<button>a</button>", u8"<input>", u8"<textarea></textarea>",
               u8"<fieldset></fieldset>", u8"<div></div>", u8"<div style='overflow: auto'></div>");
    CAPTURE(content);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td > * { height: 100%; box-sizing: border-box; margin: 0; padding: 0 }",
      u8"<table><tr><td style='height: 40px'>" + content + u8"<td style='height: 60px'>b</table>"));
  }

  TEST_CASE("BlockLayout: table structure matches the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // The header group comes first and the footer group last, wherever they are; runs of other boxes get
    // anonymous row groups, rows and cells. A table avoids floats.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid }",
      u8R"html(<table id=a><tfoot id=f><tr><td id=f1>foot</td></tr></tfoot><tbody id=b><tr><td id=b1>body</td></tr>)html"
      u8R"html(</tbody><thead id=h><tr><td id=h1>head</td></tr></thead></table>)html"
      u8R"html(<div id=t style="display: table; border-spacing: 4px"><div id=t1 style="display: table-cell">a</div>)html"
      u8R"html(text <span id=s>inline</span></div>)html"
      u8R"html(<div id=fl style="float: left; width: 50px; height: 30px"></div>)html"
      u8R"html(<table id=beside><tr><td id=x1>beside</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: floats in inline content match the render tree",
            "[Layout][BlockLayout][css2:floats]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 150px; margin-bottom: 40px }",
      u8R"html(<section>xx <span style="float: right; width: 30px; height: 25px"></span>xx xxx xxxx xx xxx xxxx x</section>)html"
      u8R"html(<section>xxx <span><b style="float: left">yy</b>xx</span> xx xxxx xxx xxxx</section>)html"
      u8R"html(<section><div style="height: 5px"></div>xx <i style="float: left; height: 20px">zz z</i> xx</section>)html"));
  }

  TEST_CASE("BlockLayout: clearance and contained floats match the render tree",
            "[Layout][BlockLayout][css2:flow-control]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".l { float: left; width: 20px } .r { float: right; width: 20px } section { width: 200px }",
      u8R"html(<section><div class=l style="height: 40px"></div><div class=r style="height: 25px"></div>)html"
      u8R"html(<div style="clear: right; height: 10px"></div><div style="clear: left; height: 10px"></div>)html"
      u8R"html(<div style="clear: both; margin-top: 5px">xx</div></section>)html"
      u8R"html(<section style="display: flow-root; border: 1px solid"><div class=l style="height: 50px"></div>x</section>)html"
      u8R"html(<section style="overflow: hidden"><div class=r style="height: 30px"></div></section>)html"
      u8R"html(<section><div style="height: 10px; margin-bottom: 20px"></div><div class=l style="height: 10px"></div>)html"
      u8R"html(<div style="margin-top: 30px; height: 10px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: floats next to collapsing margins match the render tree",
            "[Layout][BlockLayout][css2:floats]")
  {
    // The second block's margins collapse through it with its child's, so it moves once laid out, and its
    // text then flows around the float where it ends up.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 120px; display: flow-root }",
      u8R"html(<section><div style="float: left; width: 30px; height: 60px"></div>)html"
      u8R"html(<div style="margin-top: 10px"><div style="margin-top: 25px">xx xx xx xx xx xx</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: block formatting context roots avoid floats as the render tree's do",
            "[Layout][BlockLayout][css2:bfc-next-to-float]")
  {
    // Auto widths narrow beside the floats, fixed widths that don't fit move below them, and positive
    // margins the floats already reach past aren't taken off again.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".l { float: left; width: 50px; height: 30px } .r { float: right; width: 40px; height: 20px }"
      u8" .bfc { display: flow-root } section { width: 200px; display: flow-root; margin-bottom: 10px }",
      u8R"html(<section><div class=l></div><div class=bfc>xx xx</div></section>)html"
      u8R"html(<section><div class=r></div><div style="overflow: hidden; border: 1px solid">xx xxx xxxx xx</div></section>)html"
      u8R"html(<section><div class=l></div><div class=r></div><div class=bfc style="padding: 2px">x</div></section>)html"
      u8R"html(<section><div class=l style="width: 120px"></div><div class=bfc style="width: 100px; height: 10px"></div></section>)html"
      u8R"html(<section><div class=l></div><div class=bfc style="margin-left: 20px">xx</div></section>)html"
      u8R"html(<section><div class=l></div><div class=bfc style="margin-left: 80px; margin-right: 10px">xx</div></section>)html"
      u8R"html(<section><div class=l></div><div class=bfc style="height: 60px">xx</div><div class=bfc>yy</div></section>)html"
      u8R"html(<section><div class=l style="height: 10px"></div><div class=l style="width: 100px; height: 20px"></div>)html"
      u8R"html(<div class=bfc style="width: 120px; height: 5px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: scroll containers match the render tree", "[Layout][BlockLayout][css-overflow-3]")
  {
    // Scrollbars take room from a scroll container's content, between its borders and its padding: always
    // for `scroll`, if the content overflows for `auto` (laid out again with them), and a vertical one's for
    // a stable gutter. The content reaches its padding below it, the absolutely positioned boxes it contains
    // and its floats, but not past its top or start.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 120px; height: 60px; border: 3px solid; padding: 4px; margin: 0 5px 5px 0;"
      u8" display: inline-block; vertical-align: top }"
      u8" .wide { width: 200px; height: 10px } .tall { height: 100px }",
      u8R"html(<section id=s1 style="overflow: scroll">xx xx</section>)html"
      u8R"html(<section id=s2 style="overflow: auto">xx xx xx xx xx xx xx xx xx xx xx xx xx xx xx</section>)html"
      u8R"html(<section id=s3 style="overflow: auto"><div class=wide></div></section>)html"
      u8R"html(<section id=s4 style="overflow: auto"><div class=wide></div><div class=tall></div></section>)html"
      u8R"html(<section id=s5 style="overflow: auto; height: auto"><div class=wide></div>xx</section>)html"
      u8R"html(<section id=s6 style="overflow: hidden"><div class=wide></div><div class=tall></div></section>)html"
      u8R"html(<section id=s7 style="overflow: auto; scrollbar-gutter: stable">xx</section>)html"
      u8R"html(<section id=s9 style="overflow: scroll; box-sizing: border-box">xx</section>)html"
      u8R"html(<section id=s10 style="overflow: auto; direction: rtl"><div class=tall></div>xx</section>)html"
      u8R"html(<section id=s11 style="overflow: scroll; scrollbar-width: thin">xx</section>)html"
      u8R"html(<section id=s12 style="overflow: scroll; scrollbar-width: none">xx</section>)html"
      u8R"html(<section id=s13 style="overflow: auto; position: relative"><div style="position: absolute; )html"
      u8R"html(left: 150px; top: 80px; width: 10px; height: 10px"></div></section>)html"
      u8R"html(<section id=s14 style="overflow: auto"><div style="float: left; width: 30px; height: 90px"></div></section>)html"
      u8R"html(<section id=s15 style="overflow: auto; padding-bottom: 30px"><div style="height: 50px"></div></section>)html"
      u8R"html(<section id=s16 style="overflow: auto"><div style="position: relative; top: 70px">xx</div></section>)html"
      u8R"html(<section id=s17 style="overflow: auto"><div style="margin-left: -30px; margin-top: -20px; width: 10px; )html"
      u8R"html(height: 10px"></div></section>)html"
      u8R"html(<section id=s18 style="overflow: auto">xxxxxxxxxxxxxxxxxxxx</section>)html"
      u8R"html(<section id=s19 style="overflow: auto; direction: rtl"><div class=wide></div>xx</section>)html"
      u8R"html(<section id=s20 style="overflow: auto"><div class=wide></div>xx xx xx xx xx xx xx</section>)html"));
  }

  TEST_CASE("BlockLayout: shrink-to-fit scroll containers match the render tree",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    // Floats, inline blocks and absolutely positioned boxes make room for their scrollbars beside their
    // content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { position: relative } .c { overflow: scroll; border: 2px solid; padding: 3px }",
      u8R"html(<div id=a class=c style="float: left">xx xxx</div>)html"
      u8R"html(<div style="clear: both"><span id=b class=c style="display: inline-block">xxx</span> yy</div>)html"
      u8R"html(<div id=c class=c style="position: absolute; left: 300px; top: 0">xx</div>)html"
      u8R"html(<div id=d class=c style="position: absolute; left: 300px; right: 200px; top: 60px">xx</div>)html"
      u8R"html(<table><tr><td id=g class=c style="width: 60px">xx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: shrink-to-fit boxes widen for their auto scrollbars",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    // A float or absolutely positioned box given a scrollbar for its overflow is sized again with room for
    // it, as other browsers' are; the render tree keeps the width it had without, leaving none for the
    // content.
    ResolverFixture fixture {AhemDocument(
      u8"body { margin: 0 } div { overflow: auto; height: 20px }",
      u8R"html(<div id=f style="float: left">xx<br>xx<br>xx</div>)html"
      u8R"html(<div id=a style="position: absolute; left: 300px; top: 0">x<br>x<br>x</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x20\n"
             u8"    body at (0,0) size 800x0\n"
             u8"      div#f at (0,0) size 41x20\n"
             u8"        line at (0,0) size 20x10\n"
             u8"          \"xx\" at (0,0) size 20x10\n"
             u8"          br at (20,0) size 0x10\n"
             u8"        line at (0,10) size 20x10\n"
             u8"          \"xx\" at (0,10) size 20x10\n"
             u8"          br at (20,10) size 0x10\n"
             u8"        line at (0,20) size 20x10\n"
             u8"          \"xx\" at (0,20) size 20x10\n"
             u8"      div#a at (300,0) size 31x20\n"
             u8"        line at (0,0) size 10x10\n"
             u8"          \"x\" at (0,0) size 10x10\n"
             u8"          br at (10,0) size 0x10\n"
             u8"        line at (0,10) size 10x10\n"
             u8"          \"x\" at (0,10) size 10x10\n"
             u8"          br at (10,10) size 0x10\n"
             u8"        line at (0,20) size 10x10\n"
             u8"          \"x\" at (0,20) size 10x10\n");
  }

  TEST_CASE("BlockLayout: scrollbar gutters on both edges", "[Layout][BlockLayout][css-overflow-3]")
  {
    // `scrollbar-gutter: stable both-edges` takes a scrollbar's room at the start as well as the end, from
    // the content, as other browsers' do; the render tree leaves the content where it was and narrows the
    // box (webkit.org/b/266938).
    ResolverFixture fixture {AhemDocument(
      u8"body { margin: 0 } div { overflow: auto; scrollbar-gutter: stable both-edges; width: 100px; height: "
      u8"30px; border: 2px solid; padding: 3px }",
      u8R"html(<div>xx</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &div = fragments.Children[0].Children[0].Children[0];
    CHECK(BlockLayoutRectText(div.BorderBoxRect) == u8"(0,0) 110x40");
    CHECK(BlockLayoutRectText(div.ContentBoxRect) == u8"(26,5) 58x30");
    CHECK(BlockLayoutRectText(div.Lines[0].Items[0].Rect) == u8"(26,5) 20x10");
  }

  TEST_CASE("BlockLayout: auto scrollbars settle", "[Layout][BlockLayout][css-overflow-3]")
  {
    // A horizontal scrollbar's room makes the content overflow vertically, and the vertical one's narrows
    // the lines: laid out again until its scrollbars stop changing, as other browsers do. The render tree
    // leaves the lines of an anonymous block beside a block at the width they had without the scrollbars,
    // running under them.
    ResolverFixture fixture {
      AhemDocument(u8"body { margin: 0 } div { overflow: auto; width: 60px; height: 40px }",
                   u8R"html(<div><p style="width: 150px; height: 8px; margin: 0"></p>xx xx xx</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x40\n"
             u8"    body at (0,0) size 800x40\n"
             u8"      div at (0,0) size 60x40\n"
             u8"        p at (0,0) size 150x8\n"
             u8"        (anonymous) at (0,8) size 39x30\n"
             u8"          line at (0,0) size 39x10\n"
             u8"            \"xx\" at (0,0) size 20x10\n"
             u8"          line at (0,10) size 39x10\n"
             u8"            \"xx\" at (0,10) size 20x10\n"
             u8"          line at (0,20) size 39x10\n"
             u8"            \"xx\" at (0,20) size 20x10\n");
  }

  TEST_CASE("BlockLayout: viewport scrollbars match the render tree", "[Layout][BlockLayout][css-overflow-3]")
  {
    // The viewport has scrollbars for the overflow propagated to it, from the root or else the body, which
    // take room from the initial containing block.
    auto check = [](const char8_t *style, const char8_t *body)
    {
      INFO(Catch::Detail::stringify(utf8_string(style))
           << " " << Catch::Detail::stringify(utf8_string(body)));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(style, body));
    };
    check(u8"", u8R"html(<div style="height: 900px">xx xx</div>)html");
    check(u8"", u8R"html(<div style="width: 1000px; height: 10px"></div>xx)html");
    check(u8"", u8R"html(<div style="width: 1000px; height: 900px"></div>)html");
    check(u8"", u8R"html(<div style="width: 790px; height: 590px"></div>)html");
    check(u8"html { overflow: scroll }", u8R"html(<p>xx</p>)html");
    check(u8"body { overflow: hidden }", u8R"html(<div style="height: 900px">xx</div>)html");
    check(u8"html { overflow-y: hidden }", u8R"html(<div style="width: 1000px; height: 900px"></div>)html");
    check(u8"html { scrollbar-width: thin }", u8R"html(<div style="height: 900px">xx</div>)html");
    check(
      u8"",
      u8R"html(<div style="position: absolute; top: 700px; left: 900px; width: 10px; height: 10px"></div>)html");
    check(u8"", u8R"html(<div style="position: fixed; top: 700px; width: 10px; height: 10px"></div>)html");
    check(u8"html { direction: rtl }", u8R"html(<div style="height: 900px">xx</div>)html");
    check(u8"html { direction: rtl }", u8R"html(<div style="width: 1000px; height: 10px"></div>)html");
  }

  TEST_CASE("BlockLayout: flex rows match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Items sized by their flex basis, or their content, then grown or shrunk by their flex factors within
    // their min and max widths (an auto min width being their content's minimum), placed by
    // `justify-content`, auto margins and gaps, and stretched or aligned in the line.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px } div { height: 10px }",
      u8R"html(<section><div id=a>xx</div><div id=b>xxxx</div><div id=c style="width: 50px"></div></section>)html"
      u8R"html(<section><div id=d style="flex: 1"></div><div id=e style="flex: 2 1 30px"></div><div id=f style="flex-grow: 1; max-width: 40px"></div></section>)html"
      u8R"html(<section><div id=g style="width: 200px"></div><div id=h style="width: 200px; flex-shrink: 3"></div><div id=i style="width: 200px; min-width: 150px"></div></section>)html"
      u8R"html(<section style="width: 50px"><div id=j>xxx xxx</div><div id=k style="width: 10px; overflow: hidden">xxxx</div></section>)html"
      u8R"html(<section style="justify-content: center; gap: 7px"><div id=l style="width: 20px"></div><div id=m style="width: 30px"></div></section>)html"
      u8R"html(<section style="justify-content: space-between"><div id=n style="width: 20px"></div><div id=o style="width: 30px"></div><div id=p style="width: 30px"></div></section>)html"
      u8R"html(<section style="justify-content: space-around; flex-direction: row-reverse"><div id=q style="width: 20px"></div><div id=r style="width: 30px"></div></section>)html"
      u8R"html(<section style="justify-content: flex-end; padding: 5px 9px; border: 3px solid"><div id=s style="width: 20px; margin: 0 4px"></div><div id=t style="width: 30px; margin-left: auto"></div></section>)html"
      u8R"html(<section style="justify-content: space-evenly; direction: rtl"><div id=u style="width: 20px"></div><div id=v style="width: 30px"></div></section>)html"));
    // Items stretch to the line, or align in it, and auto margins in the cross axis take the room left.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px } div { width: 40px }",
      u8R"html(<section><div id=a>x</div><div id=b style="height: 30px"></div><div id=c style="max-height: 15px"></div><div id=d style="padding: 2px; border: 1px solid"></div></section>)html"
      u8R"html(<section style="align-items: center; height: 50px"><div id=e style="height: 20px"></div><div id=f style="align-self: flex-end">x</div><div id=g style="align-self: flex-start; margin: 3px">x</div><div id=h style="margin-top: auto">x</div><div id=i style="margin: auto 0">x</div></section>)html"
      u8R"html(<section style="height: 40px"><div id=j><p id=k style="height: 50%; margin: 0"></p></div><div id=l style="height: 50%"></div><div id=m style="order: -1; height: 5px; position: relative; top: 3px"></div></section>)html"
      u8R"html(<section>xxx <div id=n>x</div> xx xx <span id=o>yy</span><div id=p style="position: absolute; top: 0">x</div></section>)html"));
    // Wrapping lines, placed by `align-content` (stretched by default) and gaps, or from the bottom up.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-wrap: wrap; width: 100px; margin-bottom: 10px } div { width: 40px; "
      u8"height: 10px }",
      u8R"html(<section><div id=a></div><div id=b style="height: 20px"></div><div id=c style="flex: 1"></div><div id=d style="height: auto">x</div></section>)html"
      u8R"html(<section style="height: 80px"><div id=e></div><div id=f></div><div id=g></div><div id=h style="height: auto"></div></section>)html"
      u8R"html(<section style="height: 80px; align-content: center; gap: 5px 4px"><div id=i></div><div id=j></div><div id=k></div></section>)html"
      u8R"html(<section style="height: 80px; align-content: space-between"><div id=l></div><div id=m></div><div id=n></div><div id=o></div><div id=p></div></section>)html"
      u8R"html(<section style="height: 80px; flex-wrap: wrap-reverse"><div id=q></div><div id=r></div><div id=s style="align-self: flex-start"></div><div id=t style="height: auto"></div></section>)html"));
    // A flex container shrinks to fit as a float, from its items' widths.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; float: left; clear: left; column-gap: 3px }",
      u8R"html(<section><div id=a>xx xx</div><div id=b style="width: 30px; margin-left: 5px"></div><div id=c>x</div></section>)html"
      u8R"html(<section style="flex-wrap: wrap; width: 20px"><div id=d>xx xx</div><div id=e>xxx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex columns match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Items as high as their content, or their flex basis or height, grown or shrunk in a column whose
    // height is definite (or in one with an auto height, only as far as its min and max heights take it),
    // and as wide as the column when they stretch, or else as their content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; width: 200px; margin-bottom: 10px } div { width: "
      u8"40px }",
      u8R"html(<section><div id=a>xx xx</div><div id=b style="width: auto">xx xx xx</div><div id=c style="height: 15px; margin: 3px 5px"></div></section>)html"
      u8R"html(<section style="height: 100px"><div id=d style="flex: 1"></div><div id=e style="flex: 2 1 10px"></div><div id=f style="flex-grow: 1; max-height: 15px"></div></section>)html"
      u8R"html(<section style="height: 50px"><div id=g style="height: 40px"></div><div id=h style="height: 40px; flex-shrink: 3"></div><div id=i>xx xx xx</div></section>)html"
      u8R"html(<section style="min-height: 80px; justify-content: center; gap: 4px"><div id=j style="height: 10px"></div><div id=k style="flex: 1"></div></section>)html"
      u8R"html(<section style="height: 60px; justify-content: space-between; flex-direction: column-reverse"><div id=l style="height: 10px; margin-bottom: 3px"></div><div id=m style="height: 10px"></div><div id=n style="height: 10px"></div></section>)html"
      u8R"html(<section style="height: 60px"><div id=o style="height: 10px; margin-top: auto"></div><div id=p style="height: 10px; overflow: hidden">xx xx xx</div></section>)html"));
    // Items stretch across the column, or align in it, auto margins taking the room left; in a
    // right-to-left column from the right.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; width: 200px; margin-bottom: 10px } div { height: "
      u8"10px }",
      u8R"html(<section style="align-items: center"><div id=a>xx</div><div id=b style="align-self: flex-end; padding: 0 3px">x</div><div id=c style="align-self: stretch; max-width: 50px"></div><div id=d style="margin-left: auto">x</div><div id=e style="margin: 0 auto">x</div></section>)html"
      u8R"html(<section style="direction: rtl; padding: 0 5px 0 9px"><div id=f></div><div id=g style="width: 30px"></div><div id=h style="align-self: flex-start">xx</div><div id=i style="margin-right: 7px; width: 20px"></div></section>)html"
      u8R"html(<section>xx <div id=j>x</div> xxx<span id=k>yy</span></section>)html"));
    // Columns wrap in their height, or max height, into lines placed across by `align-content`.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; flex-wrap: wrap; width: 200px; margin-bottom: 10px "
      u8"} div { width: 40px; height: 20px }",
      u8R"html(<section style="height: 50px"><div id=a></div><div id=b style="width: 60px"></div><div id=c></div><div id=d style="width: auto">x</div></section>)html"
      u8R"html(<section style="max-height: 45px; align-content: center; column-gap: 10px"><div id=e></div><div id=f></div><div id=g></div></section>)html"
      u8R"html(<section style="height: 45px; flex-wrap: wrap-reverse; direction: rtl"><div id=h></div><div id=i></div><div id=j style="width: auto">x</div></section>)html"));
    // A column floated shrinks to fit its widest item.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; float: left }",
      u8R"html(<section><div id=a>xx xx</div><div id=b style="width: 30px; margin-left: 5px"></div><div id=c>xxxx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex baselines match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Items aligned by their first or last baselines (or their bottom edges, without one) share them, and the
    // line grows to hold them; a last-baseline group goes as far towards the end as it can.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px; align-items: baseline } div { width: "
      u8"50px }",
      u8R"html(<section><div id=a style="font-size: 20px">x</div><div id=b style="padding-top: 7px">x</div><div id=c style="height: 12px"></div><div id=d style="margin-top: 4px">x<br>x</div></section>)html"
      u8R"html(<section style="height: 80px"><div id=e style="align-self: last baseline">x<br>x</div><div id=f style="align-self: last baseline; font-size: 20px">x</div><div id=g>x</div><div id=h style="align-self: center">x</div></section>)html"
      u8R"html(<section style="flex-wrap: wrap-reverse; height: 60px"><div id=i>x</div><div id=j style="font-size: 30px">x</div></section>)html"
      u8R"html(<section><div id=k style="overflow: hidden; height: 5px">x</div><div id=l style="margin-top: auto">x</div><div id=m style="font-size: 25px">x</div></section>)html"));
    // An inline flex container sits on its line by its first baseline: its first item aligned by its
    // baseline, or else its first item's (a reversed row's last); and a flex container in an inline-block
    // gives it its last.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { margin: 0 0 10px; width: 300px } span { display: inline-flex; vertical-align: baseline }",
      u8R"html(<p>x<span id=a><b id=b style="padding-top: 9px">x</b><b id=c style="font-size: 25px">x</b></span>x</p>)html"
      u8R"html(<p>x<span id=d style="align-items: flex-end; height: 40px"><b id=e>x</b><b id=f style="align-self: baseline; font-size: 30px">x</b></span>x</p>)html"
      u8R"html(<p>x<span id=g style="flex-direction: row-reverse"><b id=h>x<br>x</b><b id=i style="height: 20px"></b></span>x</p>)html"
      u8R"html(<p>x<span id=j style="flex-direction: column; width: 40px"><b id=k>x</b><b id=l style="font-size: 20px">x</b></span>x</p>)html"
      u8R"html(<p>x<span id=m style="width: 20px; height: 20px"></span>x<i id=n style="display: inline-block"><div id=o style="display: flex"><b id=q>x<br>x</b></div></i>x</p>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned flex children match the render tree",
            "[Layout][BlockLayout][css-flexbox-1:abspos-items]")
  {
    // An absolutely positioned child's static position is where it would go as the container's only item:
    // placed by `justify-content` along the main axis and its `align-self` across it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; position: relative; width: 200px; height: 60px; margin-bottom: 10px; "
      u8"padding: 3px 7px }"
      u8" i { position: absolute; width: 30px; height: 10px; margin: 2px 4px }",
      u8R"html(<section style="justify-content: center; align-items: center"><div id=a style="width: 20px; height: 20px"></div><i id=b></i></section>)html"
      u8R"html(<section style="justify-content: flex-end; align-items: flex-end"><i id=c></i><i id=d style="align-self: flex-start; left: 5px"></i><i id=e style="top: 9px; width: auto">xx</i></section>)html"
      u8R"html(<section style="flex-direction: row-reverse; justify-content: space-around"><i id=f></i></section>)html"
      u8R"html(<section style="flex-direction: column; justify-content: space-evenly; align-items: center"><i id=g></i></section>)html"
      u8R"html(<section style="direction: rtl; align-items: flex-end"><i id=h></i></section>)html"
      u8R"html(<section style="direction: rtl; flex-direction: column; align-items: flex-start; flex-wrap: wrap-reverse"><i id=i></i></section>)html"));
  }

  TEST_CASE("BlockLayout: replaced flex items match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // An image's flex base size is its width (or its height carried through its ratio), its height follows
    // the width it's flexed to unless it's stretched, and in a column it keeps its width until it's
    // stretched.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: flex; width: 200px; margin-bottom: 10px })html"
      u8R"html( img { min-width: 0 }</style>)html"
      u8R"html(<section style="align-items: flex-start"><img id=a src="file:///image.png"><img id=b src="file:///image.png" style="flex: 1">)html"
      u8R"html(<img id=c src="file:///image.png" style="height: 20px"><img id=d src="file:///image.png" style="width: 30px; max-height: 12px"></section>)html"
      u8R"html(<section style="height: 40px"><img id=e src="file:///image.png"><img id=f src="file:///image.png" style="width: 20px; align-self: center"></section>)html"
      u8R"html(<section style="flex-direction: column; height: 100px"><img id=g src="file:///image.png"><img id=h src="file:///image.png" style="flex: 1; align-self: center">)html"
      u8R"html(<img id=i src="file:///image.png" style="width: 16px; align-self: flex-end"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"a")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: table flex items match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // A table flexes from its columns' widths, never below its minimum, and stretches its rows across the
    // line.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px } table { border-spacing: 2px } td { "
      u8"padding: 0 }",
      u8R"html(<section><table id=a><tr><td id=b>xx xx</td><td id=c>x</td></tr></table><div id=d style="flex: 1; height: 10px"></div></section>)html"
      u8R"html(<section style="height: 50px"><table id=e style="flex: 1; border: 3px solid; border-top: 0"><tr><td id=f>xx</td></tr><tr><td id=g>x</td></tr></table><div id=h style="width: 50px">x</div></section>)html"
      u8R"html(<section style="width: 30px"><table id=i style="flex-shrink: 1"><tr><td id=j>xxxx</td><td id=k>xx</td></tr></table><table id=l style="min-width: 0"><tr><td id=m>xxx</td></tr></table></section>)html"
      u8R"html(<section style="flex-direction: column; width: 100px"><table id=n><tr><td id=o>xx</td></tr></table><table id=p style="align-self: center"><tr><td id=q>x</td></tr></table></section>)html"));
  }

  TEST_CASE("BlockLayout: aspect ratios match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio]")
  {
    // An auto height comes from the width through the ratio (its content may make it taller, unless a min
    // height or overflow says otherwise); an auto width from a definite height; and min and max sizes carry
    // through the ratio from the other axis.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; margin-bottom: 10px } div { aspect-ratio: 2 }",
      u8R"html(<section><div id=a></div><div id=b style="width: 60px; padding: 3px 5px; border: 2px solid"></div><div id=c style="width: 50px; box-sizing: border-box; padding: 5px"></div></section>)html"
      u8R"html(<section><div id=d style="width: 40px">xx xx xx xx xx xx</div><div id=e style="width: 40px; min-height: 0">xx xx xx xx xx xx</div><div id=f style="width: 40px; overflow: hidden">xx xx xx</div></section>)html"
      u8R"html(<section><div id=g style="height: 30px"></div><div id=h style="height: 30px">xxxxxxxx</div><div id=i style="height: 30px; max-width: 40px"></div><div id=j style="aspect-ratio: auto 1 / 2; width: 20px; padding: 2px"></div></section>)html"
      u8R"html(<section><div id=k style="max-height: 50px"></div><div id=l style="min-height: 120px; width: 50px"></div><div id=m style="max-width: 100px; min-height: 20px"></div></section>)html"
      u8R"html(<section><div id=n style="width: 100px"><div id=o style="height: 50%; aspect-ratio: auto"></div></div><div id=p style="float: left; height: 20px"></div><div id=q style="float: left; max-height: 10px">x</div></section>)html"
      u8R"html(<section><span id=r style="display: inline-block; height: 16px">x</span><span id=s style="display: inline-block; aspect-ratio: 1; width: 25px"></span></section>)html"
      u8R"html(<section><div id=t style="min-height: 120px"></div><div id=u style="max-height: 20px"></div></section>)html"
      u8R"html(<section><div id=v style="float: left"><div id=w style="height: 20px; aspect-ratio: 3"></div></div>)html"
      u8R"html(<div id=x style="float: left; clear: left"><div id=y style="max-height: 10px; aspect-ratio: 2">xxxxxxxx</div></div>)html"
      u8R"html(<div id=z style="float: left; clear: left"><div id=z1 style="min-height: 30px; aspect-ratio: 2"></div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: images with aspect ratios match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio]")
  {
    // `aspect-ratio` replaces an image's natural ratio, or with `auto` gives it one only when it has none;
    // with `box-sizing: border-box`, a ratio alone is of its border box.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 200px; margin-bottom: 10px })html"
      u8R"html( img { display: block }</style><section>)html"
      u8R"html(<img id=b src="file:///image.png" style="aspect-ratio: 2; width: 40px">)html"
      u8R"html(<img id=c src="file:///image.png" style="aspect-ratio: 1 / 2; height: 30px"><img id=d src="file:///image.png" style="aspect-ratio: auto 3; width: 30px">)html"
      u8R"html(<img id=e src="file:///image.png" style="aspect-ratio: 2; width: 40px; padding: 4px; box-sizing: border-box">)html"
      u8R"html(<img id=f src="file:///image.png" style="aspect-ratio: auto 2; width: 40px; padding: 4px; box-sizing: border-box">)html"
      u8R"html(<img id=g style="aspect-ratio: 2; width: 40px; border: 1px solid"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"b")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes with aspect ratios match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio]")
  {
    // An auto width comes from a specified height, or from top and bottom unless left and right are set too;
    // otherwise an auto height comes from the width, even between top and bottom.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { position: relative; width: 200px; height: 100px; margin-bottom: 10px } div { position: "
      u8"absolute; aspect-ratio: 2 }",
      u8R"html(<section><div id=a style="height: 20px"></div><div id=b style="top: 10px; bottom: 50px; left: 5px"></div><div id=c style="top: 10px; bottom: 50px; left: 5px; right: 5px"></div></section>)html"
      u8R"html(<section><div id=d style="width: 40px; top: 30px"></div><div id=e style="left: 0; right: 100px"></div><div id=f style="height: 10px">xxxxxxxx</div><div id=g style="top: 0; max-height: 15px">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex items with aspect ratios match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-sizing-4:aspect-ratio]")
  {
    // An item's flex base size comes through its ratio from a definite cross size, its own or its single
    // line's when it's stretched; its height follows the width it's flexed to, and in a column its height
    // laid out at its width.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; margin-bottom: 10px } div { aspect-ratio: 2 }",
      u8R"html(<section style="align-items: flex-start"><div id=a style="height: 20px"></div><div id=b style="width: 30px"></div><div id=c style="flex: 1">x</div></section>)html"
      u8R"html(<section style="height: 30px"><div id=d></div><div id=e style="align-self: center">xx</div><div id=f style="height: 10px; box-sizing: border-box; padding: 2px; min-width: 0"></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 150px"><div id=g></div><div id=h style="width: 40px"></div><div id=i style="align-self: flex-start">xxx</div></section>)html"
      u8R"html(<section style="flex-direction: column"><div id=j style="width: 60px; flex: 1"></div><div id=k style="aspect-ratio: 1 / 2; align-self: center; width: 10px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: margin trimming matches the render tree",
            "[Layout][BlockLayout][css-box-4:margin-trim]")
  {
    // A block container trims its first children's top margins, and those collapsing with them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; border: 1px solid; margin-bottom: 10px } p { margin: 10px 0; height: 10px }",
      u8R"html(<section style="margin-trim: block-start"><p id=a></p><p id=b></p></section>)html"
      u8R"html(<section style="margin-trim: block-start"><div id=c style="margin-top: 5px"><p id=d></p></div><p id=e></p></section>)html"
      u8R"html(<section style="margin-trim: block-start"><div id=f style="margin: 7px 0"></div><p id=g></p></section>)html"
      u8R"html(<section style="margin-trim: block-start"><div id=k style="border-top: 1px solid"><p id=l></p></div><p id=m></p></section>)html"));
    // A flex container trims its items' margins at the start and end of each line along the main axis, and
    // at the start of its first line and the end of its last across it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; border: 1px solid; margin-bottom: 10px } div { width: 50px; "
      u8"height: 10px; margin: 5px 7px }",
      u8R"html(<section style="margin-trim: inline"><div id=a></div><div id=b></div></section>)html"
      u8R"html(<section style="margin-trim: block; align-items: flex-start"><div id=c></div><div id=d style="height: 20px"></div></section>)html"
      u8R"html(<section style="margin-trim: inline-end; flex-wrap: wrap; width: 121px"><div id=e></div><div id=f></div><div id=g></div></section>)html"
      u8R"html(<section style="margin-trim: block inline; flex-wrap: wrap; width: 130px"><div id=h></div><div id=i></div><div id=j></div></section>)html"
      u8R"html(<section style="margin-trim: block; flex-direction: column"><div id=k></div><div id=l></div></section>)html"
      u8R"html(<section style="margin-trim: inline-start; direction: rtl"><div id=m></div><div id=n></div></section>)html"
      u8R"html(<section style="margin-trim: inline; float: left; width: auto"><div id=o></div><div id=p></div></section>)html"));
  }

  TEST_CASE("BlockLayout: block-end margin trimming", "[Layout][BlockLayout][css-box-4:margin-trim-block]")
  {
    // A block container trims the margins at the end of its content: its last child's bottom margin, and
    // those collapsing with it. (The render tree marks them trimmed but still counts them in its height.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 200px; )html"
      u8R"html(border: 1px solid; margin-trim: block-end } p { margin: 10px 0; height: 10px })html"
      u8R"html(</style><body><section><p></p><div style="margin-bottom: 6px"><p></p></div></section>)html"
      u8R"html(<section><p></p><div></div></section>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x64\n"
             u8"    body at (0,0) size 800x64\n"
             u8"      section at (0,0) size 202x42\n"
             u8"        p at (1,11) size 200x10\n"
             u8"        div at (1,31) size 200x10\n"
             u8"          p at (0,0) size 200x10\n"
             u8"      section at (0,42) size 202x22\n"
             u8"        p at (1,11) size 200x10\n"
             u8"        div at (1,31) size 200x0\n");
  }

  TEST_CASE("BlockLayout: intrinsic sizing keywords match the render tree",
            "[Layout][BlockLayout][css-sizing-3:sizing-values]")
  {
    // `min-content`, `max-content` and `fit-content` widths, and min and max widths, size a block by its
    // content, in flow, floated, and in an inline block's intrinsic widths.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 100px; border: 1px solid; margin-bottom: 10px } div { border: 2px solid; padding: "
      u8"1px }",
      u8R"html(<section><div id=a style="width: min-content">xx xxx x</div><div id=b style="width: max-content">xx xxx x</div><div id=c style="width: fit-content">xx xxx x</div><div id=d style="width: fit-content">xxxx xxxx xxxx</div></section>)html"
      u8R"html(<section><div id=e style="min-width: max-content; width: 10px">xx xxx</div><div id=f style="max-width: min-content">xx xxx x</div><div id=g style="min-width: min-content; width: 0">xxx xx</div><div id=h style="max-width: fit-content">xx x</div></section>)html"
      u8R"html(<section><div id=i style="float: left; width: min-content">xx xxx x</div><span id=j style="display: inline-block"><div id=k style="width: max-content">xx xxx</div><div id=l style="max-width: min-content">xxxx xx</div></span></section>)html"
      u8R"html(<section><span id=m style="display: inline-block"><div id=n style="min-width: max-content">xx xxx</div></span><div id=o style="width: stretch; margin: 0 5px"></div></section>)html"
      u8R"html(<section style="width: 20px"><span id=p style="display: inline-block"><div id=q style="width: max-content">xx xxx</div></span><span id=r style="display: inline-block"><div id=s style="min-width: max-content">xx xxx</div></span></section>)html"));
    // In a flex container, keyword widths are the items' hypothetical sizes, and keyword flex bases too.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; border: 1px solid; margin-bottom: 10px } div { border: 2px "
      u8"solid }",
      u8R"html(<section><div id=a style="width: min-content">xx xxx x</div><div id=b style="width: max-content">xx xxx</div><div id=c style="flex-basis: min-content">xx xxx</div></section>)html"
      u8R"html(<section><div id=d style="flex-basis: max-content">xx xxx</div><div id=e style="flex-basis: fit-content; flex-grow: 1">xx xxx</div><div id=f style="max-width: min-content; flex-grow: 1">xx xxx</div></section>)html"
      u8R"html(<section style="flex-direction: column"><div id=g style="width: min-content">xx xxx x</div><div id=h style="width: fit-content">xx xxx x</div><div id=i style="width: max-content; align-self: flex-start">xx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex items' cross limits through their ratios match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-sizing-4:aspect-ratio]")
  {
    // An item's min and max cross sizes, carried through its ratio, limit a flex base size from the ratio
    // and its automatic minimum size.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; height: 30px; margin-bottom: 10px } div { aspect-ratio: 2 }",
      u8R"html(<section><div id=a style="max-height: 20px"></div><div id=b style="height: 10px; min-height: 15px"></div><div id=c style="min-height: 25px; height: 5px; flex-shrink: 0"></div></section>)html"
      u8R"html(<section><div id=d style="max-height: 12px; flex-grow: 1">xxxxxxxx</div><div id=e style="height: 10px; padding: 2px; align-self: flex-start"></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: auto; width: 100px"><div id=f style="max-width: 40px"></div><div id=g style="width: 10px; min-width: 20px"></div></section>)html"));

    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: flex; width: 300px; height: 40px }</style>)html"
      u8R"html(<section><img id=a src="file:///image.png" style="max-height: 16px"><img id=b src="file:///image.png" style="height: 10px; min-height: 20px; min-width: 0">)html"
      u8R"html(<img id=c src="file:///image.png" style="min-height: 24px"></section>)html"
      u8R"html(<section style="width: 2px"><img id=d src="file:///image.png" style="max-height: 4px"></section>)html"
      u8R"html(<section style="width: 2px; height: auto; align-items: flex-start"><img id=e src="file:///image.png" style="min-height: 20px"></section>)html"
      u8R"html(<section style="width: 2px; height: auto; align-items: flex-start"><div id=f style="aspect-ratio: 2; min-height: 20px"></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 2px; width: 100px; align-items: flex-start"><img id=g src="file:///image.png" style="max-width: 4px"><img id=h src="file:///image.png" style="min-width: 20px"></section>)html"
      u8R"html(<section style="flex-direction: column; height: 2px; width: 30px"><img id=i src="file:///image.png" style="max-width: 4px"></section>)html"
      u8R"html(<section style="flex-direction: column; height: 2px; width: 10px"><img id=j src="file:///image.png" style="min-width: 20px"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"a")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());
    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: tables in flex containers match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-tables-3]")
  {
    // A stretched table's height takes in its captions below it as well as above; and a table in a flex
    // container, however deep, doesn't scale its columns to their percentages.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; height: 80px; margin-bottom: 10px } td { padding: 0 }",
      u8R"html(<section><table id=a><caption id=b style="caption-side: bottom">xx</caption><tr><td>x</td></tr></table>)html"
      u8R"html(<table id=c><caption id=d>x</caption><caption id=e style="caption-side: bottom; margin: 3px">x</caption><tr><td>x</td></tr></table></section>)html"
      u8R"html(<section style="height: auto"><table id=f><tr><td style="width: 100%">x</td><td style="width: 50px">xx</td></tr></table>)html"
      u8R"html(<div id=g><table id=h><tr><td style="width: 100%">x</td><td style="width: 50px">xx</td></tr></table></div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex scroll containers match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-overflow-3]")
  {
    // A flex container that scrolls lays its items out inside its scrollbars, and scrolls over them in
    // either direction, reversed too; an item that scrolls takes its scrollbars into its sizes.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 100px; height: 50px; margin-bottom: 10px } div { width: 40px; "
      u8"height: 30px; flex-shrink: 0; border: 1px solid }",
      u8R"html(<section id=a style="overflow: auto"><div id=b></div><div id=c></div><div id=d></div></section>)html"
      u8R"html(<section id=e style="overflow: auto; flex-direction: row-reverse"><div id=f></div><div id=g></div><div id=h></div></section>)html"
      u8R"html(<section id=i style="overflow: auto; flex-direction: column"><div id=j></div><div id=k></div></section>)html"
      u8R"html(<section id=l style="overflow: scroll; flex-direction: column-reverse"><div id=m></div><div id=n></div></section>)html"
      u8R"html(<section id=o style="overflow: auto; flex-wrap: wrap"><div id=p style="width: 60px"></div><div id=q style="width: 60px"></div></section>)html"
      u8R"html(<section id=r style="overflow-y: scroll; height: auto"><div id=s style="flex: 1"></div><div id=t style="flex: 1; align-self: flex-end"></div></section>)html"
      u8R"html(<section id=u style="overflow: auto; direction: rtl"><div id=v></div><div id=w></div><div id=x></div></section>)html"
      u8R"html(<section><div id=y style="overflow: scroll; width: auto; flex-shrink: 1">xx</div><div id=z style="overflow-x: scroll; height: auto; width: auto">x</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: auto"><div id=z1 style="overflow-y: scroll; width: auto; height: auto">xx</div></section>)html"));
    // Content alignment pushing items out of the start lets scrolling reach them; padding goes below the
    // items' margin boxes.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 100px; height: 50px; margin-bottom: 10px; overflow: auto } div { "
      u8"width: 40px; height: 30px; flex-shrink: 0 }",
      u8R"html(<section id=a style="justify-content: center"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=b style="justify-content: flex-end; padding: 3px 4px"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=c style="justify-content: space-around"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=d style="justify-content: safe center"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=e style="flex-wrap: wrap; align-content: flex-end"><div style="width: 80px"></div><div style="width: 80px"></div></section>)html"
      u8R"html(<section id=f style="flex-wrap: wrap; align-content: center; padding-bottom: 5px"><div style="width: 80px; margin-bottom: 4px"></div><div style="width: 80px"></div></section>)html"
      u8R"html(<section id=g style="flex-direction: column; justify-content: flex-end; padding: 2px"><div></div><div></div></section>)html"
      u8R"html(<section id=h style="flex-wrap: wrap-reverse"><div style="width: 80px"></div><div style="width: 80px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: percentages in flex containers match the render tree",
            "[Layout][BlockLayout][css-flexbox-1]")
  {
    // A percentage flex basis or height in a column with no definite height counts as `content`; an item's
    // children resolve percentage heights against its stretched or flexed size, which counts as definite.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="flex-direction: column"><div id=a style="flex-basis: 50%">x</div><div id=b style="height: 50%">x</div><div id=c style="flex: 1 1 30%">xx</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 100px"><div id=d style="flex-basis: 50%">x</div><div id=e style="height: 20%">x</div><div id=f style="flex: 1"><div id=g style="height: 50%"></div></div></section>)html"
      u8R"html(<section style="height: 60px"><div id=h><div id=i style="height: 50%"></div></div><div id=j style="align-self: flex-start"><div id=k style="height: 50%">x</div></div></section>)html"
      u8R"html(<section><div id=l style="height: 40px"></div><div id=m><div id=n style="height: 50%"></div></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 80px"><div id=o style="flex: 1 0 0"><div id=p style="height: 25%"></div></div><div id=q style="flex: 2 0 0"><div id=r style="height: 100%; min-height: 0"></div></div></section>)html"
      u8R"html(<section style="flex-direction: column; min-height: 50px"><div id=s style="flex: 1"><div id=t style="height: 50%"></div></div></section>)html"
      u8R"html(<section style="flex-wrap: wrap; height: 60px"><div id=u style="width: 150px"><div id=v style="height: 50%"></div></div><div id=w style="width: 150px">x</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 70px"><div id=x style="flex-basis: 10%; flex-shrink: 0"><div id=y style="height: 100%"></div></div><div id=z style="height: 40%; flex-shrink: 0"></div></section>)html"
      u8R"html(<section style="flex-direction: column"><div id=a1 style="flex: 0 0 40px"><div id=a2 style="height: 50%"></div></div><div id=a3 style="height: 30px"><div id=a4 style="height: 50%"></div></div>)html"
      u8R"html(<div id=a5 style="height: 30px; flex-grow: 1; min-height: 40px"><div id=a6 style="height: 50%"></div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex edge cases match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Order, percentage margins and padding (of the container's width), floated and `display: contents`
    // children, auto cross margins in too little room, baselines in a column, nested containers,
    // percentage gaps, and relatively positioned items.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section><div id=a style="order: 2">a</div><div id=b style="order: -1">bb</div><div id=c>c</div></section>)html"
      u8R"html(<section style="height: 40px"><div id=d style="margin: 5% 10%; padding: 2% 1%">x</div><div id=e style="float: left; width: 30px">x</div></section>)html"
      u8R"html(<section><span id=f style="display: contents"><div id=g>x</div><div id=h>xx</div></span>text</section>)html"
      u8R"html(<section style="height: 20px; align-items: flex-start"><div id=i style="margin: auto 0; height: 40px"></div><div id=j style="margin-top: auto; height: 50px"></div></section>)html"
      u8R"html(<section style="flex-direction: column; align-items: baseline"><div id=k style="font-size: 20px">x</div><div id=l>x</div></section>)html"
      u8R"html(<section><div id=m style="display: flex; flex: 1; flex-direction: column"><div id=n style="flex: 1">x</div></div><div id=o style="display: flex; width: 50px; flex-wrap: wrap"><div id=p style="width: 30px">x</div><div id=q style="width: 30px">x</div></div></section>)html"
      u8R"html(<section style="gap: 5% 10%; flex-wrap: wrap; height: 100px"><div id=r style="width: 90px">x</div><div id=s style="width: 90px">x</div><div id=t style="width: 90px">x</div></section>)html"
      u8R"html(<section><div id=u style="position: relative; left: 10px; top: 5px">x</div><div id=v style="flex: 1; min-width: 0; overflow: hidden">xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 60px; flex-wrap: wrap; align-content: space-between; width: 100px"><div id=w style="height: 40px; width: 20px"></div><div id=x style="height: 40px; width: 30px"></div></section>)html"
      u8R"html(<section style="align-items: last baseline; flex-wrap: wrap-reverse"><div id=y style="font-size: 30px">x<br>x</div><div id=z>x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex containers' intrinsic widths match the render tree",
            "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Shrink-to-fit flex containers: rows and columns, wrapping, with gaps, items' limits and margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; margin-bottom: 10px } .f { display: flex; float: left; clear: left; border: "
      u8"1px solid } div div { border: 1px solid }",
      u8R"html(<section><div id=a class=f style="flex-direction: column"><div>xx xxx</div><div>x</div></div>)html"
      u8R"html(<div id=b class=f style="flex-wrap: wrap"><div>xx xxx</div><div>xxxx</div></div>)html"
      u8R"html(<div id=c class=f style="gap: 7px"><div>xx</div><div style="margin: 0 4px">x</div><div>xxx</div></div>)html"
      u8R"html(<div id=d class=f><div style="max-width: 20px">xx xxx</div><div style="min-width: 60px">x</div><div style="width: 30px; flex-basis: 50px">x</div></div>)html"
      u8R"html(<div id=e class=f style="flex-direction: column; flex-wrap: wrap; height: 40px"><div style="height: 30px">xx</div><div style="height: 30px">xxx</div></div></section>)html"
      u8R"html(<section style="position: relative; height: 60px"><div id=f style="display: flex; position: absolute; gap: 3px"><div>xx xx</div><div>x x x</div></div>)html"
      u8R"html(<div id=g style="display: flex; position: absolute; top: 30px; right: 0; flex-direction: column"><div>xx xx</div><div>x</div></div></section>)html"
      u8R"html(<section style="width: 30px"><div id=h class=f><div>xx xxx</div><div>xxxx xx</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid tracks match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // Fixed, percentage, flexible and intrinsic tracks, with gaps, sized by the items in them, spanning ones
    // too; items stretched across their areas by default.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="grid-template-columns: 50px 20% 1fr 2fr"><div id=a>x</div><div id=b>xx</div><div id=c>xxx</div><div id=d>x</div><div id=e>xxxxx xx</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 1fr; gap: 5px 7px"><div id=f>xx xx</div><div id=g>xxx</div><div id=h style="grid-column: span 2">xxxxxxxxxx</div><div id=i>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content max-content minmax(30px, 1fr) fit-content(40px)"><div id=j>xx xx</div><div id=k>xx xx</div><div id=l>xx</div><div id=m>xxx xxx xxx</div></section>)html"
      u8R"html(<section style="grid-template-rows: 30px 1fr; height: 120px; grid-template-columns: 1fr 1fr"><div id=n>x</div><div id=o style="grid-row: 1 / 3">xx<br>xx</div><div id=p>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(3, 60px); grid-auto-rows: 25px"><div id=q style="grid-column: 2; grid-row: 2">x</div><div id=r>x</div><div id=s style="grid-column: 1 / -1">x</div><div id=t style="grid-row: span 2">x<br>x<br>x</div></section>)html"
      u8R"html(<section style="grid-auto-flow: column; grid-template-rows: 20px 20px"><div id=u>x</div><div id=v>xx</div><div id=w>xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: 100px 100px; grid-auto-flow: row dense"><div id=x style="grid-column: span 2">x</div><div id=y style="grid-column: 2">x</div><div id=z>x</div></section>)html"));
    // Self and content alignment, and auto margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; height: 100px; margin-bottom: 10px; grid-template-columns: "
      u8"100px 100px; grid-template-rows: 40px 40px } div { border: 1px solid }",
      u8R"html(<section><div id=a style="justify-self: start">x</div><div id=b style="justify-self: center; align-self: end">x</div><div id=c style="justify-self: end; align-self: center">x</div><div id=d style="margin: auto">x</div></section>)html"
      u8R"html(<section style="justify-content: center; align-content: end"><div id=e>x</div><div id=f style="margin-left: auto; margin-top: 5px">x</div></section>)html"
      u8R"html(<section style="justify-content: space-between; align-content: space-around; justify-items: start; align-items: start"><div id=g>x</div><div id=h>x</div><div id=i style="grid-column: span 2">x</div></section>)html"
      u8R"html(<section style="justify-content: space-evenly; align-content: stretch; grid-template-rows: auto auto; direction: rtl"><div id=j>x</div><div id=k>x</div><div id=l style="width: 30px; justify-self: end">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid placement by names and intrinsic grid widths match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // Shrink-to-fit grid containers take their columns' intrinsic sizes.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; margin-bottom: 10px } .g { display: grid; float: left; clear: left; border: "
      u8"1px solid; gap: 3px } div div { border: 1px solid }",
      u8R"html(<section><div id=a class=g style="grid-template-columns: auto 1fr 20px"><div>xx xxx</div><div>xxxx</div><div>x</div></div>)html"
      u8R"html(<div id=b class=g style="grid-template-columns: minmax(10px, max-content) fit-content(30px)"><div>xx xxx</div><div>xxxxxx xx</div></div>)html"
      u8R"html(<div id=c class=g><div style="grid-column: span 2">xxxxxxx</div><div>x</div><div>xx</div></div></section>)html"
      u8R"html(<section style="position: relative; height: 40px"><div id=d style="display: grid; position: absolute; grid-template-columns: 1fr 1fr"><div>xx xx</div><div>x</div></div></section>)html"));
    // Named lines and areas, and auto repeats.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="grid-template-columns: [a] 50px [b c] 60px [d] 1fr [e]"><div id=a style="grid-column: b / e">x</div><div id=b style="grid-column: a">x</div><div id=c style="grid-column: c / span d">x</div></section>)html"
      u8R"html(<section style="grid-template-areas: 'head head' 'side main'; grid-template-columns: 80px 1fr"><div id=d style="grid-area: main">x</div><div id=e style="grid-area: head">x</div><div id=f style="grid-area: side">x</div><div id=g style="grid-column: main-start / main-end">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(auto-fill, 70px); gap: 5px"><div id=h>x</div><div id=i>x</div><div id=j>x</div><div id=k>x</div><div id=l>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(auto-fit, minmax(50px, 1fr))"><div id=m>x</div><div id=n>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 20px [x] repeat(auto-fill, [y] 40px) 30px; gap: 4px"><div id=o style="grid-column: y 2">x</div><div id=p style="grid-column: -2">x</div></section>)html"
      u8R"html(<section style="grid-template-rows: repeat(auto-fill, 20px); height: 70px; grid-auto-flow: column"><div id=q>x</div><div id=r>x</div><div id=s>x</div><div id=t>x</div></section>)html"
      u8R"html(<div style="width: 300px; margin-bottom: 10px"><div id=s4 style="display: grid; float: left; grid-auto-flow: column; grid-template-rows: repeat(auto-fill, 20px); height: 50px; border: 1px solid"><div>x</div><div>xx</div><div>x</div><div>xxx</div><div>x</div></div></div>)html"
      u8R"html(<div style="width: 300px; clear: left; margin-bottom: 10px"><div id=s5 style="display: grid; float: left; grid-auto-flow: column; grid-template-rows: repeat(auto-fill, 20px); min-height: 45px; border: 1px solid"><div>x</div><div>xx</div><div>x</div><div>xxx</div></div></div>)html"
      u8R"html(<section style="grid-template-columns: 20px repeat(auto-fit, 40px) 30px; gap: 6px; justify-content: space-between"><div id=u>x</div><div id=v style="grid-column: -2">x</div><div id=w style="grid-column: -3">x</div></section>)html"
      u8R"html(<section style="grid-template-rows: repeat(auto-fill, 25px); min-height: 60px; grid-auto-flow: column"><div id=x>x</div><div id=y>x</div><div id=z>x</div><div id=z1>x</div></section>)html"
      u8R"html(<div style="width: 300px; clear: left; margin-bottom: 10px"><div id=s6 style="display: grid; float: left; grid-template-columns: repeat(auto-fill, 30px); aspect-ratio: 2 / 1; min-height: 50px"><div>x</div><div>xx</div><div>x</div><div>x</div><div>x</div></div></div>)html"
      u8R"html(<div style="width: 300px; clear: left; margin-bottom: 10px"><div id=s7 style="display: grid; width: 90px; grid-template-columns: 30px 30px 30px; aspect-ratio: 3 / 1"><div>x<br>x<br>x</div><div>x</div><div>x</div><div>x<br>x<br>x<br>x</div></div></div>)html"));
  }

  TEST_CASE("BlockLayout: grid baselines match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // An inline grid sits on the line by its first row's first item, or one aligned by its baseline there;
    // a grid aligned by its baseline in a flex line by the same, and by its last row's for `last baseline`.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 400px; margin-bottom: 10px } .g { display: inline-grid; grid-template-columns: "
      u8"40px 40px; border: 1px solid; vertical-align: baseline } .g > span { border: 1px solid }",
      u8R"html(<section>xx <span id=a class=g><span style="padding-top: 8px">x</span><span>xx<br>xx</span><span>x</span></span> xx)html"
      u8R"html( <span id=b class=g style="align-items: start"><span style="padding-top: 3px">x</span><span style="align-self: baseline; padding-top: 12px">x</span></span>)html"
      u8R"html( <span id=c class=g><span style="grid-column: 2; grid-row: 1">x</span><span style="grid-column: 1; grid-row: 1 / 3"></span></span>)html"
      u8R"html( <span id=d class=g style="grid-template-rows: 30px"><span style="overflow: hidden">x</span></span> xx</section>)html"
      u8R"html(<section style="display: flex; align-items: baseline"><div id=e style="display: grid; grid-template-columns: 30px 30px; margin-top: 5px"><div>x</div><div style="font-size: 20px">x</div><div>x</div></div>)html"
      u8R"html(<div id=f style="font-size: 30px">x</div><div id=g style="display: grid; align-self: last baseline"><div>x</div><div style="padding-bottom: 9px">x</div></div>)html"
      u8R"html(<div id=h style="display: grid; align-self: last baseline; grid-template-columns: 20px 20px"><div>x</div><div style="grid-row: 1 / 3">x<br>x<br>x</div><div style="padding-top: 2px">x</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid items aligned by their baselines match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // Items aligned by their first or last baselines in a row share them, which sizes auto rows; in a
    // column, by their margin boxes' starts or ends.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="grid-template-columns: 60px 60px 60px; align-items: baseline"><div id=a style="padding-top: 10px">x</div><div id=b style="font-size: 30px">x</div><div id=c style="margin-top: 7px">x<br>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px 60px; grid-template-rows: 80px; align-items: last baseline"><div id=d style="padding-bottom: 10px">x</div><div id=e>x<br>x</div><div id=f style="font-size: 25px">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 1fr"><div id=g style="align-self: baseline">x</div><div id=h style="align-self: baseline; font-size: 24px; padding-top: 4px">x</div><div id=i style="align-self: last baseline">x</div><div id=j style="align-self: baseline; grid-row: span 2">xx<br>xx</div><div id=k style="align-self: baseline; padding-top: 15px">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 100px; justify-items: baseline"><div id=l style="margin-left: 12px">x</div><div id=m>x</div><div id=n style="justify-self: last baseline; margin-right: 9px">x</div><div id=o style="justify-self: last baseline">xx</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto; justify-items: baseline"><div id=p style="margin-left: 20px">x</div><div id=q>xxx</div><div id=r>x</div><div id=s style="direction: rtl; margin-right: 6px">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px; align-items: baseline"><div id=t></div><div id=u style="height: 30px"></div><div id=v style="height: 50%">x</div><div id=w>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px 60px; align-items: baseline; height: 100px"><div id=x style="height: 30%; padding-top: 6px"></div><div id=y style="padding-top: 20px">x</div><div id=z style="font-size: 26px">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned grid children match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // A positioned grid is its absolutely positioned children's containing block: each's is its grid area,
    // or the padding box's edge where a line is auto or outside the grid. A static grid's are placed at its
    // content box's start.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; position: relative; width: 300px; margin-bottom: 10px; padding: 5px 7px; "
      u8"border: 2px solid; grid-template-columns: 50px 1fr 80px; grid-template-rows: 30px 40px; gap: 4px "
      u8"6px } i { position: absolute; border: 1px solid }",
      u8R"html(<section><div id=a>x</div><i id=b style="grid-area: 2 / 2; inset: 0">x</i><i id=c style="grid-column: 1 / 3; grid-row: 1; right: 0">x</i>)html"
      u8R"html(<i id=d style="grid-column: 2 / auto; top: 3px; left: 4px; width: 50%; height: 50%">x</i><i id=e style="grid-row: 3; grid-column: 8">x</i><i id=f>x</i></section>)html"
      u8R"html(<section style="justify-content: center; align-content: space-between; height: 120px; grid-template-columns: 50px 50px"><i id=g style="grid-column: 1 / 2; grid-row: 1 / 2; inset: 0"></i><i id=h style="grid-column: 2; grid-row: 2; bottom: 0; right: 0">x</i></section>)html"
      u8R"html(<section style="height: 60px; grid-template-rows: 1fr"><i id=q style="justify-self: center; align-self: end">x</i><i id=r style="grid-column: 2; justify-self: stretch; align-self: stretch; margin: 3px auto"></i><i id=s style="grid-column: 3; justify-self: end; margin-right: 4px; top: 5px">x</i></section>)html"
      u8R"html(<section style="grid-template-areas: 'p q r' 's t u'"><i id=l style="grid-area: t; inset: 2px">x</i><i id=m style="grid-column: q-start / u-end; grid-row: auto / s; left: 0; top: 0">x</i></section>)html"
      u8R"html(<div style="position: relative; padding: 3px"><section style="position: static"><div id=n>x</div><i id=o>x</i><i id=p style="grid-area: 2 / 2; left: 10px">x</i></section></div>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned children of right-to-left grids",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // A right-to-left grid's columns run from the right for its absolutely positioned children's grid areas
    // too, an auto end line at the left padding edge, and their self alignment's start is on the right. (The
    // render tree places their areas from the left.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid; position: relative; )html"
      u8R"html(direction: rtl; width: 300px; padding: 5px 7px; border: 2px solid; grid-template-columns: 50px 1fr 80px; )html"
      u8R"html(grid-template-rows: 30px 40px; gap: 4px 6px } i { position: absolute; height: 10px }</style>)html"
      u8R"html(<body><section><i style="grid-column: 1; grid-row: 2; left: 0; top: 0; width: 10px"></i>)html"
      u8R"html(<i style="grid-column: 2 / -1; inset: 0; height: auto"></i><i style="grid-column: 1; grid-row: 2; width: 12px"></i>)html"
      u8R"html(<i style="grid-column: 1; grid-row: 1; justify-self: center; width: 12px"></i><i style="grid-column: 2; grid-row: 2; justify-self: end; width: 12px"></i>)html"
      u8R"html(<i style="grid-column: 3; grid-row: 1; justify-self: start; margin-right: 3px; width: 12px"></i></section>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x88\n"
             u8"    body at (0,0) size 800x88\n"
             u8"      section at (0,0) size 318x88\n"
             u8"        i at (2,41) size 10x10\n"
             u8"        i at (9,2) size 244x84\n"
             u8"        i at (297,41) size 12x10\n"
             u8"        i at (149.5,7) size 12x10\n"
             u8"        i at (2,41) size 12x10\n"
             u8"        i at (74,7) size 12x10\n");
  }

  TEST_CASE("BlockLayout: replaced grid items match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // An image sits at its area's start at its natural size, its width or height carried through its ratio,
    // unless its self alignment stretches it; it sizes auto tracks by its own size.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid; width: 200px; margin-bottom: 10px })html"
      u8R"html( img { border: 1px solid }</style>)html"
      u8R"html(<section style="grid-template-columns: 50px auto 1fr; grid-template-rows: 40px"><img id=a src="file:///image.png"><img id=b src="file:///image.png" style="width: 20px">)html"
      u8R"html(<img id=c src="file:///image.png" style="height: 15px; justify-self: end; align-self: center"></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px; grid-template-rows: 30px"><img id=d src="file:///image.png" style="justify-self: stretch"><img id=e src="file:///image.png" style="align-self: stretch; justify-self: stretch"></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto"><img id=f src="file:///image.png" style="width: 50%"><img id=g src="file:///image.png" style="max-width: 5px; margin: 3px"></section>)html"
      u8R"html(<section style="grid-template-columns: min-content 1fr min-content"><img id=h src="file:///image.png" style="width: 50%"><div>x</div><img id=i src="file:///image.png" style="max-width: 80%"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"a")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: table and aspect-ratio grid items match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // A table is as wide as its columns within its area unless it's stretched; a box with a ratio takes its
    // height from its width in its area, or its width from a definite height, unless it's stretched
    // explicitly. (The render tree counts a stretched table's top border twice.)
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px } table { border-spacing: 2px } td { "
      u8"padding: 0 }",
      u8R"html(<section style="grid-template-columns: 100px auto"><table id=a><tr><td>xx xx</td><td>x</td></tr></table><table id=b style="justify-self: center"><tr><td>x</td></tr></table></section>)html"
      u8R"html(<section style="grid-template-columns: 20px 1fr; grid-template-rows: 50px"><table id=c><tr><td>xxxx</td></tr></table><table id=d style="width: 100%; border: 2px solid; border-top: 0"><tr><td>x</td></tr><tr><td>x</td></tr></table></section>)html"
      u8R"html(<section style="grid-template-columns: 80px 80px 80px"><div id=e style="aspect-ratio: 2"></div><div id=f style="aspect-ratio: 1; justify-self: start">xx</div><div id=g style="aspect-ratio: 4; align-self: start"></div></section>)html"
      u8R"html(<section style="grid-template-columns: 80px auto; grid-template-rows: 30px"><div id=h style="aspect-ratio: 2"></div><div id=i style="aspect-ratio: 1 / 2; height: 20px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid items with percentage margins and padding match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // Percentages of an item's margins and padding are of its grid area's width once its columns are sized,
    // and count as 0 in its contributions to them. (The render tree's preferred widths resolve percentages
    // of padding against a grid area from an earlier layout, if there was one.)
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px } div { border: 1px solid }",
      u8R"html(<section style="grid-template-columns: 100px 200px"><div id=a style="margin: 10%">x</div><div id=b style="padding: 5% 10%">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto"><div id=c style="margin-left: 10%">xx</div><div id=d style="padding-left: 20%">xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: 1fr 2fr"><div id=e style="margin: 5%">xx xx</div><div id=f style="padding: 5%">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content max-content"><div id=g style="margin-right: 50%">xx xx</div><div id=h>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 150px; grid-template-rows: auto"><div id=i style="margin-top: 10%; padding-bottom: 10%">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid scroll containers match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // A grid that clips its overflow scrolls over its tracks and items, its end padding below them, and as
    // far past its start edges as its content alignment pushes them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 200px; height: 60px; padding: 4px 6px; margin-bottom: 10px; "
      u8"overflow: auto } div { border: 1px solid }",
      u8R"html(<section id=s1 style="grid-template-columns: 150px 150px; grid-template-rows: 50px 50px"><div id=a>x</div><div id=b>x</div><div id=c>x</div></section>)html"
      u8R"html(<section id=s2 style="grid-template-columns: 250px; grid-auto-rows: 40px; justify-content: end; align-content: end"><div id=d>x</div><div id=e>x</div></section>)html"
      u8R"html(<section id=s3 style="grid-template-columns: 300px; justify-content: center; overflow: hidden"><div id=f style="margin-left: 20px">x</div></section>)html"
      u8R"html(<section id=s4 style="grid-template-columns: 100px 100px; direction: rtl; overflow-x: scroll"><div id=g style="width: 150px">x</div><div id=h>x</div></section>)html"
      u8R"html(<section id=s5 style="grid-template-columns: 100px; overflow: auto"><div id=i style="height: 100px; margin-bottom: 15px">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid margin trimming matches the render tree",
            "[Layout][BlockLayout][css-box-4:margin-trim]")
  {
    // A grid container trims its items' margins on its edges: those in its first and last rows and columns.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid; "
      u8"grid-template-columns: auto 1fr auto } div { margin: 5px 7px; border: 1px solid }",
      u8R"html(<section style="margin-trim: block"><div id=a>x</div><div id=b>x</div><div id=c>x</div><div id=d>x</div><div id=e style="grid-column: span 2">x</div></section>)html"
      u8R"html(<section style="margin-trim: inline"><div id=f>xx</div><div id=g>x</div><div id=h>xxx</div><div id=i>x</div></section>)html"
      u8R"html(<section style="margin-trim: inline-start block-end; direction: rtl"><div id=j>x</div><div id=k>x</div><div id=l>x</div><div id=m>x</div></section>)html"
      u8R"html(<section style="margin-trim: block; float: left; width: auto"><div id=p>xx xx</div><div id=q style="grid-row: 2">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: subgrids match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // A subgrid's tracks are its parent's over its area, less its margins, borders and padding at its edges,
    // and its items size them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid } .s { display: grid; grid-template-columns: subgrid; grid-column: 1 / -1 }",
      u8R"html(<section style="grid-template-columns: auto auto auto"><div id=a>x</div><div id=b>xx</div><div id=c>x</div><div id=s1 class=s><div id=d>xxxx</div><div id=e>x</div><div id=f>xxx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 50px 1fr 2fr; gap: 10px"><div id=s2 class=s style="padding: 0 5px; margin-left: 3px"><div id=g>x</div><div id=h>x</div><div id=i>x</div><div id=j>x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content 1fr; column-gap: 8px"><div id=s3 class=s style="column-gap: 2px; border-left-width: 20px"><div id=k>xx xx</div><div id=l>x</div></div><div id=m>x</div></section>)html"));
    // Rows, both axes, subgrids in subgrids, inherited line names, and right-to-left grids.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid } .r { display: grid; grid-template-rows: subgrid; grid-row: span 3 } .b { display: grid; "
      u8"grid-template: subgrid / subgrid } .s { display: grid; grid-template-columns: subgrid; grid-column: "
      u8"1 / -1 }",
      u8R"html(<section style="grid-template-columns: 1fr 1fr; grid-auto-rows: auto"><div id=s1 class=r><div id=a>x</div><div id=b>xx<br>xx</div><div id=c>x</div></div><div id=s2 class=r style="padding-top: 6px"><div id=d>x<br>x<br>x</div><div id=e>x</div><div id=f>x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: auto 50px auto; grid-template-rows: auto auto; gap: 4px"><div id=s3 class=b style="grid-column: 1 / 4; grid-row: 1 / 3; padding: 3px"><div id=g>xxx</div><div id=h class=b style="grid-column: 2 / 4"><div id=i>x</div><div id=j>xxxxx</div></div><div id=k style="grid-row: 2">xx<br>xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: [a] 40px [b] auto [c] auto [d]"><div id=s4 class=s style="grid-column: b / d; grid-template-columns: subgrid [x] [y]"><div id=l style="grid-column: b">x</div><div id=m style="grid-column: x">xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 30px auto 60px; direction: rtl"><div id=s5 class=s style="padding-right: 4px"><div id=n>xxx</div><div id=o>x</div><div id=p style="direction: ltr">xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 30px auto 60px"><div id=s6 class=s style="direction: rtl; margin-left: 5px"><div id=q>xxx</div><div id=r>x</div><div id=s>xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 50px 1fr; width: 200px"><div id=s7 class=r style="grid-template-columns: 1fr 1fr; padding: 0 4px"><div id=t>xx xx</div><div id=u>x</div><div id=v style="grid-row: 2">xx xx xx</div></div><div id=w>xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto auto; justify-content: start"><div id=s8 class=s style="padding: 0 10px; border-right-width: 6px"><div id=x style="grid-column: 2">x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 60px; justify-content: start"><div id=s9 class=s style="direction: rtl"><div id=y>xxx</div><div id=z>x</div><div id=z2>xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 100px auto 100px"><div id=s10 class=s style="padding: 0 5% 0 10%; margin-right: 4%"><div id=a2>x</div><div id=b2>xx</div><div id=c2>x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 1fr 1fr; grid-auto-rows: auto"><div id=s11 class=r style="padding-top: 10%; margin-bottom: 5%"><div id=d2>x</div><div id=e2>x</div><div id=f2>x</div></div><div id=g2>xx<br>xx</div></section>)html"
      u8R"html(<section style="grid-template-columns: 1fr"><div id=s12 class=r style="grid-row: span 2; grid-template-columns: repeat(auto-fill, 50px)"><div id=h2>x</div><div id=i2>x<br>x<br>x</div><div id=j2>x</div><div id=k2>x</div><div id=l2>x</div><div id=m2>x</div><div id=n2>x</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: masonry containers match the render tree", "[Layout][BlockLayout][css-grid-3]")
  {
    // Items go to the shortest track, within the tolerance, below the items before them, or where their
    // style places them; the grid axis's tracks are sized by the items that may go in them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid-lanes; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: "
      u8"1px solid }",
      u8R"html(<section style="grid-template-columns: 50px 50px"><div id=a style="height: 60px">x</div><div id=b>x</div><div id=c>x</div><div id=d>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 1fr; gap: 4px 6px"><div id=e>xx xx</div><div id=f>xxxx</div><div id=g style="grid-column: span 2">x</div><div id=h style="grid-column: 3">x<br>x</div><div id=i>xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(3, 40px); fit-tolerance: infinite"><div id=j style="height: 40px">x</div><div id=k>x</div><div id=l>x</div><div id=m>x</div><div id=n>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(3, 40px); fit-tolerance: 0"><div id=o style="height: 25px">x</div><div id=p style="height: 15px">x</div><div id=q>x</div><div id=r>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(auto-fill, 70px); height: 80px; align-content: center"><div id=s>x</div><div id=t>xx</div><div id=u style="order: -1">xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content 1fr; float: left; width: auto"><div id=v>xx xx</div><div id=w>xxx</div><div id=x>x</div></section>)html"
      u8R"html(<section style="grid-auto-flow: column; grid-template-rows: 30px 30px; clear: left"><div id=y style="width: 40px">x</div><div id=z>x</div><div id=a2>x</div></section>)html"));
    // Intrinsic widths along masonry columns, `auto-fit` as `auto-fill`, subgrids in the
    // grid axis, baselines, absolutely positioned children, scroll containers and margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid-lanes; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: "
      u8"1px solid }",
      u8R"html(<section id=s1 style="grid-auto-flow: column; grid-template-rows: 20px 20px; float: left; width: auto"><div id=a>xx</div><div id=b>xxxx</div><div id=c>x</div></section>)html"
      u8R"html(<div style="width: 20px; clear: left"><section id=s9 style="grid-auto-flow: column; grid-template-rows: 20px 20px; float: left; width: auto"><div id=y>xx</div><div id=z>xxxx</div><div id=a2>x xx</div></section></div>)html"
      u8R"html(<section id=s3 style="clear: left; grid-template-columns: repeat(auto-fit, 60px); justify-content: center"><div id=f>x</div><div id=g>x</div></section>)html"
      u8R"html(<section id=s4 style="grid-template-columns: 40px auto 40px"><div id=h>x</div><div id=i style="display: grid; grid-template-columns: subgrid; grid-template-rows: subgrid; grid-column: span 2"><div id=j>xxx</div><div id=k>x</div></div><div id=l>x</div></section>)html"
      u8R"html(<p style="margin: 0 0 10px">a <section id=s5 style="display: inline-grid-lanes; width: 60px; grid-template-columns: 1fr 1fr; vertical-align: baseline"><div id=m>x<br>x</div><div id=n>x</div></section> b</p>)html"
      u8R"html(<section id=s6 style="grid-template-columns: 50px 50px; position: relative"><div id=o>x</div><div id=p style="position: absolute; grid-column: 2; top: 0">x</div><div id=q>x</div></section>)html"
      u8R"html(<section id=s7 style="grid-template-columns: 100px 100px; height: 30px; overflow: auto"><div id=r style="height: 50px">x</div><div id=s>x</div><div id=t>x</div></section>)html"
      u8R"html(<section id=s8 style="grid-template-columns: 80px 80px; row-gap: 7px"><div id=u style="margin: 5px 3px">x</div><div id=v style="margin-top: 10px">x</div><div id=w style="margin: 0 auto">x</div><div id=x style="justify-self: end">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: content alignment along masonry columns", "[Layout][BlockLayout][css-grid-3]")
  {
    // `justify-content` aligns the items along masonry columns by what they take of the container. (The
    // render tree aligns them by the space the columns' gaps leave, as if they took none.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid-lanes; width: 300px; )html"
      u8R"html(grid-auto-flow: column; grid-template-rows: 20px; justify-content: center } div { width: 10px; )html"
      u8R"html(height: 10px }</style><body><section><div></div><div style="width: 20px"></div></section>)html"};
    (void)fixture.Document->UpdateStyleIfNeeded();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x20\n"
             u8"    body at (0,0) size 800x20\n"
             u8"      section at (0,0) size 300x20\n"
             u8"        div at (135,0) size 10x10\n"
             u8"        div at (145,0) size 20x10\n");
  }

  TEST_CASE("BlockLayout: float avoiders with a block size in vertical writing modes",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A block formatting context root with an auto inline size narrows beside a float, as horizontally,
    // whatever its block size; the render tree checks its physical width instead, so with `width` set it
    // takes the whole line and goes past the float (see KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } )html"
      u8R"html(body { margin: 0; font: 10px Ahem; height: 100px } )html"
      u8R"html(.f { float: left; width: 10px; height: 30px }</style>)html"
      u8R"html(<div id=f class=f></div><div id=a style="display: flow-root; width: 20px"></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (780,0) size 20x600\n"
             u8"    body at (0,0) size 20x100\n"
             u8"      div#f at (10,0) size 10x30\n"
             u8"      div#a at (0,30) size 20x70\n");
  }

  TEST_CASE("BlockLayout: positioned inline containing blocks in vertical-rl",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An absolutely positioned box in a relatively positioned inline box is placed in the inline box's
    // padding box, the block axis flipped as everywhere in `vertical-rl`; the render tree places it from the
    // unflipped side (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } )html"
      u8R"html(body { margin: 5px; font: 10px Ahem } )html"
      u8R"html(#cb { position: relative; width: 150px; height: 200px }</style>)html"
      u8R"html(<div id=cb>xx <span id=i style="position: relative; padding: 2px">xx )html"
      u8R"html(<span id=a style="position: absolute; left: 0; bottom: 0">x</span> xx</span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (640,0) size 160x600\n"
             u8"    body at (5,5) size 150x590\n"
             u8"      div#cb at (0,0) size 150x200\n"
             u8"        line at (140,0) size 10x200\n"
             u8"          \"xx \" at (140,0) size 10x30\n"
             u8"          span#i at (138,30) size 14x54\n"
             u8"          \"xx \" at (140,32) size 10x30\n"
             u8"          \"xx\" at (140,62) size 10x20\n"
             u8"        span#a at (138,74) size 10x10\n"
             u8"          line at (0,0) size 10x10\n"
             u8"            \"x\" at (0,0) size 10x10\n");
  }

  TEST_CASE("BlockLayout: content alignment in vertical flex scroll containers",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A flex scroll container's items are aligned along the main axis within its content box, less its
    // scrollbars, as horizontally; in vertical writing modes the render tree doesn't lay it out again for
    // the horizontal scrollbar its vertical one brings, which is on the inline axis there, so it aligns
    // them as if that took no room (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-lr } )html"
      u8R"html(body { margin: 0; font: 10px Ahem } .f { display: flex; overflow: auto; )html"
      u8R"html(border: 1px solid; justify-content: flex-end; height: 50px; width: 30px } )html"
      u8R"html(.f > * { border: 1px solid; flex: none }</style>)html"
      u8R"html(<div id=f class=f><div id=k>xxxxxx</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 32x600\n"
             u8"    body at (0,0) size 32x600\n"
             u8"      div#f at (0,0) size 32x52\n"
             u8"        div#k at (1,-32) size 9x62\n"
             u8"          line at (1,1) size 10x60\n"
             u8"            \"xxxxxx\" at (1,1) size 10x60\n");
  }

  TEST_CASE("BlockLayout: absolutely positioned children of sideways-lr grids",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A grid's absolutely positioned child's area runs from its column lines, from the bottom in
    // `sideways-lr`, or else from the padding edges; the render tree places it from the top (see
    // KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: sideways-lr } body { margin: 0; font: 10px Ahem } )html"
      u8R"html(.g { display: grid; border: 1px solid; padding: 2px 3px 4px 5px } .g > * { border: 1px solid })html"
      u8R"html(</style><div id=g class=g style="position: relative; grid-template-columns: 30px 60px; height: 110px">)html"
      u8R"html(<div id=a>xx</div><div id=b style="position: absolute; grid-column: 1; justify-self: center">x</div>)html"
      u8R"html(<div id=c style="position: absolute; grid-column: 2; top: 3px">x</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 22x600\n"
             u8"    body at (0,0) size 22x600\n"
             u8"      div#g at (0,482) size 22x118\n"
             u8"        div#b at (1,51) size 12x12\n"
             u8"          line at (1,1) size 10x10\n"
             u8"            \"x\" at (1,1) size 10x10\n"
             u8"        div#c at (1,4) size 12x12\n"
             u8"          line at (1,1) size 10x10\n"
             u8"            \"x\" at (1,1) size 10x10\n"
             u8"        div#a at (6,83) size 12x30\n"
             u8"          line at (1,1) size 10x28\n"
             u8"            \"xx\" at (1,9) size 10x20\n");
  }

  TEST_CASE(
    "BlockLayout: replaced and inline-level boxes and lists in vertical writing modes match the render tree",
    "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Images, inline-blocks and list markers sit on the lines along the inline axis; sticky boxes and scroll
    // containers follow the block axis.
    RegisterAhem();
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      PageInFrameFixture fixture(
        utf8_string {
          u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 10px Ahem } html { writing-mode: )html"}
          + writingMode
          + u8R"html( } section { margin: 5px; height: 150px }</style>)html"
            u8R"html(<section>xx <img id=natural src="file:///image.png"> yy <img src="file:///image.png" )html"
            u8R"html(style="width: 30px"> <span id=ib style="display: inline-block; padding: 2px; border: 1px )html"
            u8R"html(solid">x xx</span> z</section><section><img src="file:///image.png" style="display: block; )html"
            u8R"html(height: 25%; margin: 0 auto"><img src="file:///image.png" style="float: left; width: 20px">)html"
            u8R"html(xx xx xx</section><ul id=u><li id=l1>xx</li><li id=l2 style="list-style-position: inside">)html"
            u8R"html(x</li></ul><ol><li id=l3>xx</li></ol><section id=sc style="overflow: auto; width: 80px; )html"
            u8R"html(height: 50px"><div id=s style="position: sticky; top: 2px; left: 3px">x</div><div )html"
            u8R"html(style="width: 30px; height: 90px">xx</div></section>)html",
        SizeI(800, 600));
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
      (void)fixture.Document->UpdateLayout();
      auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"natural")).GetCachedImage();
      REQUIRE(cachedImage);
      REQUIRE(cachedImage->HasImage());

      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      ApplyStickyPositions(fragments);
      CheckFragmentsMatchRenderTree(fragments, LayoutPoint {}, tree);
    }
  }

  TEST_CASE("BlockLayout: orthogonal flows match the render tree", "[Layout][BlockLayout]")
  {
    RegisterAhem();
    // A vertical box in a horizontal flow: its inline size comes from its containing block's height if
    // definite, or else the viewport's; its block size from its content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { margin: 0 } .v { writing-mode: vertical-rl; border: 2px solid; padding: 1px 3px; margin: 4px "
      u8"5px 6px 7px } "
      u8"#h { height: 120px }",
      u8R"html(<div class=v id=a>xx xxx x</div><div id=h><div class=v id=b>xx xxx xxxx xx xx</div></div>)html"
      u8R"html(<div class=v id=c style="height: 50px; width: 30px">xx xx</div><div class=v id=e style="margin: 0 auto">xx</div><p>after</p>)html"));
    // A horizontal box in a vertical flow.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-lr } body { margin: 0 } .h { writing-mode: horizontal-tb; border: 2px "
      u8"solid; "
      u8"padding: 1px 3px; margin: 4px 5px 6px 7px }",
      u8R"html(<div class=h id=a>xx xxx x</div><div style="width: 90px"><div class=h id=b>xx xxx xxxx</div></div>)html"
      u8R"html(<p>after</p>)html"));
    // Floats, inline-blocks, auto margins, percentages and absolutely positioned boxes. Auto margins beside
    // floats, and shrink-to-fit containers around these boxes, are the render tree's own (see "auto margins
    // of orthogonal float avoiders" and "shrink-to-fit containers around orthogonal boxes").
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-rl", u8"sideways-lr"})
    {
      CAPTURE(writingMode);
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string(u8"body { margin: 0 } .v { writing-mode: ") + writingMode
          + u8"; border: 1px solid; padding: 2px } #w { height: 150px }",
        u8R"html(<div id=w><div class=v id=f style="float: left; margin: 3px">xx xxx</div>)html"
        u8R"html(<div class=v id=g style="float: right; height: 50%">xx xx xx</div>xxx <span class=v id=i )html"
        u8R"html(style="display: inline-block">x xx</span> xx<div class=v id=m style="margin: 0 auto; height: 40px; )html"
        u8R"html(clear: both">xx</div></div><div style="position: relative; height: 100px"><div class=v id=p )html"
        u8R"html(style="position: absolute; top: 5px; right: 6px; margin: 1px 2px 3px 4px">xx xxx</div></div>)html"));
    }
    // Horizontal boxes in a sideways-lr flow, its line-left at the bottom.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: sideways-lr } body { margin: 0 } .h { writing-mode: horizontal-tb; border: 1px "
      u8"solid; margin: 1px 2px 3px 4px }",
      u8R"html(<div class=h id=a>xx xxx</div><div class=h id=b style="float: left">xx</div>x <span class=h )html"
      u8R"html(id=c style="display: inline-block">x</span>)html"));
    // An inline-block in another writing mode sits on its bottom margin edge rounded to a whole pixel; one
    // clipping its overflow on its bottom margin edge as it is.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"",
      u8R"html(<p>xx <span id=o style="display: inline-block; writing-mode: vertical-rl; padding: 0.3px">x</span> )html"
      u8R"html(<span id=c style="display: inline-block; overflow: hidden; height: 20.4px">x</span> x</p>)html"));
  }

  TEST_CASE(
    "BlockLayout: orthogonal boxes in positioned and flex and grid and table layout match the render tree",
    "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Orthogonal boxes absolutely positioned (at their static positions or by their insets), as flex and grid
    // items, as table cells and tables, with a percentage height, in each direction across the flow.
    // Collapsed borders all alike, as the render tree pairs up an orthogonal cell's along its own axes (see
    // "collapsed borders of orthogonal table cells").
    RegisterAhem();

    struct OrthogonalPair
    {
      const char8 *Outer;
      const char8 *Inner;
    };

    for (auto [outer, inner] : {OrthogonalPair {u8"horizontal-tb", u8"vertical-rl"},
                                OrthogonalPair {u8"horizontal-tb", u8"vertical-lr"},
                                OrthogonalPair {u8"horizontal-tb", u8"sideways-rl"},
                                OrthogonalPair {u8"horizontal-tb", u8"sideways-lr"},
                                OrthogonalPair {u8"vertical-rl", u8"horizontal-tb"},
                                OrthogonalPair {u8"vertical-lr", u8"horizontal-tb"},
                                OrthogonalPair {u8"sideways-lr", u8"horizontal-tb"}})
    {
      CAPTURE(outer, inner);
      auto css = utf8_string(u8"html { writing-mode: ") + outer
                 + u8" } body { margin: 0 } .v { writing-mode: " + inner
                 + u8"; border: 1px solid; border-left-width: 3px; padding: 1px 2px 3px 4px }";
      // The render tree mirrors inline boxes in `sideways-lr` (see "inline boxes in sideways-lr"), so there
      // the inline-level one isn't in one.
      auto inlineLevel =
        utf8_string(outer) == u8"sideways-lr"
          ? utf8_string(u8"xx <span class=v id=q style=\"position: absolute\">x xx</span>")
          : utf8_string(u8"<span>xx <span class=v id=q style=\"position: absolute\">x xx</span></span>");
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<div style="position: relative; block-size: 80px; padding: 5px">x<div class=v id=p )html"
        u8R"html(style="position: absolute">xx xxx</div>)html"
          + inlineLevel
          + u8R"html(<div class=v id=r style="position: absolute; inset-block-start: 3px; )html"
            u8R"html(inset-inline-end: 4px">x</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<div style="display: flex; block-size: 100px"><div class=v id=a>xx xxx</div><div class=v )html"
        u8R"html(id=b style="flex: 1">xx</div><div class=v id=s style="width: 25px; height: 40px; min-height: )html"
        u8R"html(50px">x</div><div class=v id=u style="max-width: 15px; flex: 1">xx xx</div></div><div )html"
        u8R"html(style="display: flex; flex-direction: column; )html"
        u8R"html(inline-size: 200px"><div class=v id=c>xx xxx</div></div><div style="display: flex; )html"
        u8R"html(flex-direction: column; block-size: 45px"><div class=v id=d style="flex: 1">x xx xxx</div>)html"
        u8R"html(</div><div style="display: flex; flex-direction: column; block-size: 20px"><div class=v id=w )html"
        u8R"html(style="flex: 1">xxxx</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<div style="display: grid; grid-template-columns: 50px auto; block-size: 120px"><div )html"
        u8R"html(class=v id=a>xx xxx</div><div class=v id=b>xx xx xx</div><div class=v id=g style="width: )html"
        u8R"html(30px; max-height: 50px; min-width: 40px">x xx</div></div><div style="display: grid; )html"
        u8R"html(grid-template-rows: 35px 50px; justify-content: start"><div class=v id=j>xx xxx xx</div>)html"
        u8R"html(<div class=v id=k style="grid-row: 1 / 3">x xx xxx xx</div></div><div style="display: grid; )html"
        u8R"html(grid-template-rows: min-content 10px; block-size: 150px"><div class=v id=l>xx xxx xx</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<table><tr><td class=v id=a>xx xxx</td><td>xx</td></tr></table><div style="block-size: )html"
        u8R"html(60px"><div class=v id=h style="block-size: 50%">xx xx xx</div></div><table class=v id=t><tr>)html"
        u8R"html(<td>xx xx</td><td>x</td></tr></table><table style="border-collapse: collapse; border: 4px )html"
        u8R"html(solid"><tr><td class=v id=cc style="border: 4px solid">xx xxx</td><td style="border: 4px solid">)html"
        u8R"html(xx</td></tr><tr><td style="border: 4px solid">x</td><td class=v style="border: 4px solid; overflow: auto">x xx</td>)html"
        u8R"html(</tr></table>)html"));
    }
  }

  TEST_CASE("BlockLayout: auto margins of orthogonal float avoiders",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Auto margins centre a float avoider in the line beside the floats, in an orthogonal flow too; the
    // render tree centres an orthogonal one in its whole containing block and then moves it past the floats
    // (see KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 }</style><div style="float: left; width: 22px; )html"
      u8R"html(height: 100px"></div><div style="float: right; width: 26px; height: 100px"></div><div id=n )html"
      u8R"html(style="writing-mode: vertical-rl; width: 16px; height: 46px; margin: 0 auto"></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x100\n"
             u8"    body at (0,0) size 800x46\n"
             u8"      div at (0,0) size 22x100\n"
             u8"      div at (774,0) size 26x100\n"
             u8"      div#n at (390,0) size 16x46\n");
  }

  TEST_CASE("BlockLayout: shrink-to-fit containers around orthogonal boxes",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An orthogonal box's width in its flow is its height, laid out where its containing block's height
    // isn't known, so a float around it is as wide; the render tree counts only its borders and padding,
    // before it's laid out (see KNOWN-ISSUES.md).
    // @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 10px Ahem }</style>)html"
      u8R"html(<div style="float: left; border: 1px solid"><div id=s style="writing-mode: )html"
      u8R"html(vertical-rl; border: 1px solid; padding: 2px">xx xxx xx</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x98\n"
             u8"    body at (0,0) size 800x0\n"
             u8"      div at (0,0) size 18x98\n"
             u8"        div#s at (1,1) size 16x96\n"
             u8"          line at (3,3) size 10x90\n"
             u8"            \"xx xxx xx\" at (3,3) size 10x90\n");
  }

  TEST_CASE("BlockLayout: inline boxes in sideways-lr", "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An inline box runs up the line in `sideways-lr`, as its text does; the render tree's bounding box for
    // it runs down from the top (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>html { writing-mode: sideways-lr } )html"
                             u8R"html(body { margin: 0; font: 10px Ahem }</style><div>x<span id=s>xx )html"
                             u8R"html(<b>x</b></span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 10x600\n"
             u8"    body at (0,0) size 10x600\n"
             u8"      div at (0,0) size 10x600\n"
             u8"        line at (0,0) size 10x600\n"
             u8"          \"x\" at (0,590) size 10x10\n"
             u8"          span#s at (0,550) size 10x40\n"
             u8"          \"xx \" at (0,560) size 10x30\n"
             u8"          b at (0,550) size 10x10\n"
             u8"          \"x\" at (0,550) size 10x10\n");
  }

  TEST_CASE("BlockLayout: collapsed borders of orthogonal table cells",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An orthogonal cell takes its halves of the collapsed borders on its physical sides, so its column is
    // as wide as its left and right halves need and its row as high as its top and bottom ones; the render
    // tree pairs them up along the cell's own axes (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {AhemDocument(
      u8".v { writing-mode: vertical-rl; border: 1px solid; border-left-width: 3px; padding: 1px 2px 3px 4px "
      u8"}",
      u8R"html(<table style="border-collapse: collapse; border: 6px solid"><tr><td style="border: 1px solid">x</td>)html"
      u8R"html(<td class=v id=z style="border-left: 8px solid">x xx</td></tr></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x56\n"
             u8"    body at (0,0) size 800x56\n"
             u8"      table at (0,0) size 48x56\n"
             u8"        tbody at (3,3) size 42x50\n"
             u8"          tr at (0,0) size 42x50\n"
             u8"            td at (0,0) size 19x50\n"
             u8"              line at (4,20) size 10x10\n"
             u8"                \"x\" at (4,20) size 10x10\n"
             u8"            td#z at (19,0) size 23x50\n"
             u8"              line at (8,4) size 10x40\n"
             u8"                \"x xx\" at (8,4) size 10x40\n");
  }

  TEST_CASE("BlockLayout: scroll container table cells match the render tree", "[Layout][BlockLayout]")
  {
    // A cell its row stretches keeps its content box where its alignment moves its content, and scrolls
    // as far as its stretched client box.
    RegisterAhem();
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 2px solid; padding: 1px 2px 3px 4px }",
      u8R"html(<table><tr><td>x<br>x<br>x</td><td style="overflow: auto">x</td><td style="overflow: auto; vertical-align: top">x</td></tr><tr><td style="overflow: auto">xxxx</td><td>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: grid containers in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Columns run along the inline axis and rows along the block axis, sized by their items, with gaps,
    // placement, alignment, baselines, subgrids and masonry.
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .g { display: grid; margin: 3px; border: 1px solid; padding: 2px 3px 4px 5px }"
            u8" .g > * { border: 1px solid }",
        u8R"html(<div id=g1 class=g style="grid-template-columns: 40px 1fr auto; grid-template-rows: auto 30px; )html"
        u8R"html(gap: 3px 5px; height: 160px"><div id=a>xx</div><div id=b style="grid-column: 2 / 4">x xx</div>)html"
        u8R"html(<div id=c style="justify-self: end">x</div><div id=d style="align-self: center">xx</div>)html"
        u8R"html(<div id=e style="grid-row: 1 / 3; grid-column: 3">x</div></div><div id=g2 class=g )html"
        u8R"html(style="grid-template-columns: repeat(auto-fill, 30px); grid-auto-flow: column dense; height: 100px; )html"
        u8R"html(justify-content: center; align-items: baseline"><div id=f>x</div><div id=h style="font-size: 20px">)html"
        u8R"html(x</div><div id=i style="grid-column: span 2">xx</div></div><div id=g3 class=g style="grid-template: )html"
        u8R"html(auto auto / repeat(3, auto); direction: rtl"><div id=j>x</div><div id=k class=g style="grid-column: )html"
        u8R"html(span 2; grid-template-columns: subgrid"><div id=l>xx</div><div id=m>x</div></div></div>)html"
        u8R"html(<div id=g4 class=g style="display: grid-lanes; grid-template-columns: repeat(3, 1fr); height: 120px">)html"
        u8R"html(<div id=n>xx xx</div><div id=o>x</div><div id=p>xxx</div><div id=q>x</div></div>)html"));
      // Absolutely positioned children in grid areas, which the render tree doesn't flip along the inline
      // axis in `sideways-lr` (see "absolutely positioned children of sideways-lr grids").
      auto positioned =
        utf8_stringview {writingMode} == u8"sideways-lr"
          ? u8""
          : u8R"html(<div id=f style="position: absolute; grid-area: s; justify-self: center">x</div>)html"
            u8R"html(<div id=h style="position: absolute; grid-column: 2; top: 3px">x</div>)html";
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .g { display: grid; margin: 3px; border: 1px solid; padding: 2px 3px 4px 5px }"
            u8" .g > * { border: 1px solid }",
        u8R"html(<div id=g1 class=g style="overflow: auto; height: 60px; width: 40px; grid-template-columns: )html"
        u8R"html(50px 50px; grid-auto-rows: 30px; padding: 4px"><div id=a>x</div><div id=b>x</div><div id=c>x)html"
        u8R"html(</div></div><div id=g2 class=g style="position: relative; grid-template-areas: 'h h' 's m'; )html"
        u8R"html(grid-template-columns: 30px 60px; height: 110px"><div id=d style="grid-area: h">xx</div>)html"
        u8R"html(<div id=e style="grid-area: m">x</div>)html"
          + utf8_string {positioned}
          + u8R"html(</div><div id=g3 class=g style="direction: rtl; grid-template-columns: 20px 40px; )html"
            u8R"html(justify-items: start; position: relative"><div id=i>x</div><div id=j style="margin: 0 auto">x</div>)html"
            u8R"html(</div>)html"));
    }
  }

  TEST_CASE("BlockLayout: boxes in opposed parallel writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A box whose writing mode runs its block or inline axis the other way from its container's lays out
    // its content in its own coordinates; its overflow, and the positioned boxes in it, reach its
    // container's.
    for (auto [outer, inner] :
         {std::pair {u8"vertical-rl", u8"vertical-lr"}, std::pair {u8"vertical-lr", u8"vertical-rl"},
          std::pair {u8"vertical-rl", u8"sideways-lr"}, std::pair {u8"sideways-lr", u8"vertical-rl"}})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + outer + u8" } #m { writing-mode: " + inner
          + u8"; margin: 4px 5px 6px 7px; border: 1px solid; padding: 2px; height: 100px }"
            u8" #s { overflow: auto; height: 80px; width: 60px; border: 1px solid; position: relative }",
        u8R"html(<div id=a>xx</div><div id=m><div id=b style="margin-left: 3px">xx xx</div><div id=c )html"
        u8R"html(style="width: 30px; height: 140px">x</div><div id=d style="float: left; width: 10px">x</div>)html"
        u8R"html(xx</div><div id=s><div id=e style="writing-mode: )html"
          + utf8_string {inner}
          + u8R"html(; width: 90px; height: 20px">x</div><div id=f style="position: absolute; top: 5px; )html"
            u8R"html(left: 70px">x</div></div>)html"));
      // Positioned boxes in the other writing mode, whose insets are on their containing block's sides.
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + outer + u8" } .o { writing-mode: " + inner
          + u8"; border: 1px solid } #cb { position: relative; height: 150px; width: 120px }",
        u8R"html(<div id=cb><div id=a>xx</div><div id=r class=o style="position: relative; top: 5px; )html"
        u8R"html(left: 3px; margin: 1px 2px 3px 4px">xx</div><div id=p class=o style="position: absolute; )html"
        u8R"html(right: 6px; bottom: 7px; margin: 2px 3px 4px 5px">x xx</div><div id=q class=o )html"
        u8R"html(style="position: absolute; top: 10%">xx</div></div>)html"));
    }
  }

  TEST_CASE("BlockLayout: flex containers in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Rows run along the inline axis and columns along the block axis, with wrapping, alignment, gaps,
    // auto margins, flexing and baselines, and the items' percentages against the container.
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .f { display: flex; margin: 3px; border: 1px solid; padding: 2px 3px 4px 5px }"
            u8" .f > * { border: 1px solid }",
        u8R"html(<div id=f1 class=f style="height: 150px; gap: 3px 5px"><div id=a style="flex: 1">xx</div>)html"
        u8R"html(<div id=b style="height: 30px; margin-left: auto">x</div><div id=c style="align-self: center">)html"
        u8R"html(xx xx</div></div><div id=f2 class=f style="flex-wrap: wrap; height: 60px; width: 50px; )html"
        u8R"html(align-content: space-between; justify-content: flex-end"><div id=d>xx xx</div><div id=e>xxx</div>)html"
        u8R"html(<div id=g>x</div></div><div id=f3 class=f style="flex-direction: column; height: 120px; )html"
        u8R"html(width: 80px"><div id=h style="flex: 1 0 20px">x</div><div id=i style="width: 50%">xx</div>)html"
        u8R"html(<div id=j style="align-self: flex-end">x</div></div><div id=f4 class=f style="align-items: baseline">)html"
        u8R"html(<div id=k style="padding-right: 7px">x</div><div id=l style="font-size: 20px">x</div></div>)html"
        u8R"html(<div id=f5 class=f style="flex-direction: row-reverse; direction: rtl; height: 100px">)html"
        u8R"html(<div id=m>x</div><div id=n style="order: -1">xx</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .f { display: flex; margin: 3px; border: 1px solid } .f > * { border: 1px solid }",
        u8R"html(<div id=f1 class=f style="flex-direction: column-reverse; flex-wrap: wrap-reverse; )html"
        u8R"html(height: 70px; width: 40px; align-items: flex-start"><div id=a>xx xx</div><div id=b>x</div>)html"
        u8R"html(<div id=c>xxxx</div></div><div id=f2 class=f style="height: 40px"><div id=d>xxxxxx</div>)html"
        u8R"html(<div id=e style="min-height: 0; flex: 1 1 0">xxxx</div></div>x <span id=f3 class=f )html"
        u8R"html(style="display: inline-flex; align-items: baseline"><span id=g>x</span><span id=h )html"
        u8R"html(style="font-size: 20px">x</span></span> x<div id=f4 class=f style="position: relative; )html"
        u8R"html(height: 90px; justify-content: center; align-items: flex-end"><div id=i style="position: )html"
        u8R"html(absolute">xx</div><div id=j style="aspect-ratio: 2; height: 20px"></div></div>)html"));
      // A scroll container, whose items the render tree places as if its horizontal scrollbar took no room
      // (see "content alignment in vertical flex scroll containers"), which shows where it's at their start,
      // in `sideways-lr`.
      if (utf8_stringview {writingMode} != u8"sideways-lr")
      {
        CheckBlockLayoutMatchesRenderTree(AhemDocument(
          utf8_string {u8"html { writing-mode: "} + writingMode
            + u8" } .f { display: flex; margin: 3px; border: 1px solid } .f > * { border: 1px solid }",
          u8R"html(<div id=f5 class=f style="overflow: auto; height: 50px; width: 30px"><div id=k )html"
          u8R"html(style="flex: none">xxxxxx</div></div>)html"));
      }
    }
  }

  TEST_CASE("BlockLayout: tables in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Rows stack along the block axis and columns along the inline axis, sized by their cells' content,
    // with spans, captions, the collapsing border model and a table height shared between the rows.
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } td { border: 1px solid; padding: 1px 2px 3px 4px }",
        u8R"html(<table id=t style="border-spacing: 2px 5px"><caption id=c style="caption-side: bottom">xx xx</caption><tr id=r1>)html"
        u8R"html(<td id=a>x</td><td id=b>xx xx xxx</td></tr><tr id=r2><td id=c2 colspan=2>xx</td></tr>)html"
        u8R"html(<tr><td id=d rowspan=2>x x</td><td id=e style="vertical-align: middle">x</td></tr><tr>)html"
        u8R"html(<td id=f style="width: 30px">x</td></tr></table>)html"
        u8R"html(<table id=t2 style="border-collapse: collapse; width: 80px; height: 120px"><tr><td id=g )html"
        u8R"html(style="border-width: 3px">x</td><td id=h>xx</td></tr><tr><td id=i style="height: 40px">x</td>)html"
        u8R"html(<td id=j>x</td></tr></table>)html"
        u8R"html(<table id=t3 style="table-layout: fixed; height: 150px; direction: rtl"><col style="height: 50px">)html"
        u8R"html(<tr><td id=k>x</td><td id=l>xx</td></tr></table>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } td { border: 1px solid } table { margin: 4px; border-collapse: collapse }",
        u8R"html(<table id=t1 style="border: 3px solid"><tr><td id=a style="border: 4px dashed">xx</td><td id=b>)html"
        u8R"html(x</td></tr><tr><td id=c colspan=2 style="border-left-width: 5px">xxx</td></tr></table>)html"
        u8R"html(<table id=t2 style="direction: rtl"><tr><td id=d style="border-top: 3px double">x</td>)html"
        u8R"html(<td id=e>x</td></tr></table>)html"));
    }
  }

  TEST_CASE("BlockLayout: positioned boxes in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Insets are physical, and resolve against the containing block's physical sizes; auto insets and
    // sizes resolve along the containing block's logical axes, and static positions are where the boxes
    // would be in flow.
    for (auto writingMode : {u8"horizontal-tb", u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { margin: 5px } #cb { position: relative; width: 150px; height: 200px; padding: 3px "
            u8"4px 5px"
            u8" 6px; border: 1px solid } .a { position: absolute }",
        u8R"html(<div id=cb><div id=r style="position: relative; left: 7px; top: 10%; width: 30px; )html"
        u8R"html(height: 20px"></div><div id=a1 class=a style="left: 10px; top: 20px; width: 30px; height: 40px">)html"
        u8R"html(</div><div id=a2 class=a style="right: 10%; bottom: 5px">xx</div><div id=a3 class=a )html"
        u8R"html(style="left: 10px; right: 20px; top: 5px; bottom: 15px; margin: auto; width: 50px; height: 60px">)html"
        u8R"html(</div><div id=a4 class=a>x</div><div id=a5 class=a style="left: 0; right: 0; top: 0">x xx</div>)html"
        u8R"html(xx <span id=a6 class=a>x</span> xx</div><div id=a7 style="position: fixed; right: 3px; )html"
        u8R"html(top: 4px">x</div>)html"));
      // Right to left, positioned inline boxes as containing blocks, shrink-to-fit sizes, percentages and
      // sticky offsets.
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { margin: 5px } #cb { position: relative; direction: rtl; width: 150px; height: 200px "
            u8"}"
            u8" .a { position: absolute }",
        u8R"html(<div id=cb>xx <span id=i style="position: relative; padding: 2px">xx</span> )html"
        u8R"html(<div id=a2 class=a style="top: 10%; )html"
        u8R"html(width: 20%; height: 25%">x</div><div id=a3 class=a style="right: 5px">xx xx xx</div>)html"
        u8R"html(<div id=a4 class=a style="direction: ltr">xx</div><div id=s style="position: sticky; top: 3px; )html"
        u8R"html(left: 4px">x</div></div><div id=cb2 style="position: relative; direction: rtl; padding: 0 6px">)html"
        u8R"html(<div>xx</div><div id=b1 class=a>x</div><p id=b2 class=a style="margin: 0 3px">xx</p></div>)html"));
      // A relatively positioned inline box as the containing block, which the render tree gets wrong in
      // `vertical-rl` (see "positioned inline containing blocks in vertical-rl").
      if (utf8_stringview {writingMode} != u8"vertical-rl")
      {
        CheckBlockLayoutMatchesRenderTree(AhemDocument(
          utf8_string {u8"html { writing-mode: "} + writingMode
            + u8" } body { margin: 5px } #cb { position: relative; direction: rtl; width: 150px; height: "
              u8"200px }",
          u8R"html(<div id=cb>xx <span id=i style="position: relative; padding: 2px">xx <span id=a1 )html"
          u8R"html(style="position: absolute; left: 0; bottom: 0">x</span> xx</span></div>)html"));
      }
    }
  }

  TEST_CASE("BlockLayout: floats in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Floats go to the line-left or line-right (the top or bottom, or in `sideways-lr` the bottom or top),
    // lines and blocks that establish formatting contexts avoid them, and `clear` moves boxes past them.
    for (auto writingMode : {u8"horizontal-tb", u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { height: 200px } .l { float: left; width: 20px; height: 30px; margin: 2px 3px 4px "
            u8"5px }"
            u8" .r { float: right; width: 25px; height: 40px }",
        u8R"html(<div id=a><div id=f1 class=l></div><div id=f2 class=r></div>xx xx xx xx xx xx xx xx</div>)html"
        u8R"html(<div id=b style="overflow: hidden">x</div><div id=c style="clear: both">x</div>)html"
        u8R"html(<div id=d><span id=e class=l>x</span>xx xx xx</div>)html"));
      // Right to left, logical floats, shrink-to-fit floats and floats that clear others.
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { height: 200px } div { margin: 3px } .s { float: inline-start; border: 1px solid }"
            u8" .e { float: inline-end; padding: 2px }",
        u8R"html(<div id=a style="direction: rtl"><span id=f1 class=s>xx xx</span><span id=f2 class=e>x</span>)html"
        u8R"html(xx xx xx xx xx xx</div><div id=b><span id=f3 class=s>x</span><span id=f4 class=s )html"
        u8R"html(style="clear: inline-start">xxx</span><span id=f5 style="float: left; width: 30%">x</span>)html"
        u8R"html(xx xx xx</div><div id=c style="display: flow-root"><div id=f6 class=e>x</div></div>)html"));
    }
  }

  TEST_CASE("BlockLayout: vertical block flow matches the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Blocks stack along the block axis, from the right in `vertical-rl` and from the left in
    // `vertical-lr`, as tall as the inline axis allows, their margins collapsing along the block axis.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-rl } div { border: 1px solid; margin: 5px 3px 7px 2px }",
      u8R"html(<div id=a style="width: 30px; height: 100px">x</div><div id=b style="padding: 4px 6px">xx</div><div id=c style="height: 50%; margin-left: 20px">x</div>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-lr } div { border: 1px solid; margin: 5px 3px 7px 2px }",
      u8R"html(<div id=a style="width: 30px; height: 100px">x</div><div id=b style="padding: 4px 6px">xx</div><div id=c style="height: 50%; margin-right: 20px">x</div>)html"));
    // Text wraps into lines stacked along the block axis, aligned along the inline axis; inline boxes take
    // their padding and borders along it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-rl } p { margin: 4px; height: 60px; border: 1px solid }",
      u8R"html(<p id=a>xx xx xx xxx</p><p id=b style="text-align: center">x xx</p><p id=c style="direction: rtl">xx x</p>)html"
      u8R"html(<p id=d>x <span id=e style="padding: 2px 3px; border: 1px solid">yy y</span> z</p>)html"
      u8R"html(<p id=f style="line-height: 20px">xx xx</p><p id=g style="text-align: end; width: 50px">x</p>)html"));
    // Text combined upright takes an em along the line, in vertical typographic modes; upright text and
    // decorated text run along the line as other text does.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-rl } p { height: 100px }",
      u8R"html(<p>x <span id=t style="text-combine-upright: all">12</span> xx <span id=u style="text-orientation: )html"
      u8R"html(upright">ab</span> <span id=w style="text-decoration: underline; text-emphasis: dot">xx</span></p>)html"
      u8R"html(<p style="writing-mode: sideways-rl">x <span id=v style="text-combine-upright: all">12</span> x</p>)html"));
    for (auto writingMode : {u8"sideways-rl", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } p { margin: 4px; height: 60px; border: 1px solid }",
        u8R"html(<p id=a>xx xx xx</p><p id=b style="text-align: left">x xx</p><p id=c style="padding-top: 7px">xx</p>)html"));
    }
  }

  TEST_CASE("BlockLayout: grid margin trimming after collapsed tracks",
            "[Layout][BlockLayout][css-box-4:margin-trim]")
  {
    // Collapsed `auto-fit` tracks before an item don't keep it off the grid's edge. (The render tree fails an
    // assertion measuring this, so only styles are resolved.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid; width: 300px; margin-trim: inline-start; )html"
      u8R"html(grid-template-columns: repeat(auto-fit, 60px) } div { margin: 0 7px; height: 10px }</style>)html"
      u8R"html(<body><section><div style="grid-column: 3"></div><div style="grid-column: 4"></div></section>)html"};
    (void)fixture.Document->UpdateStyleIfNeeded();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x10\n"
             u8"    body at (0,0) size 800x10\n"
             u8"      section at (0,0) size 300x10\n"
             u8"        div at (0,0) size 53x10\n"
             u8"        div at (67,0) size 46x10\n");
  }

  TEST_CASE("BlockLayout: multi-column containers' flows match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    // Blocks balanced into columns, one taller than the rest breaking across them.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } .m { width: 200px; columns: 3; column-gap: 12px; padding: 4px; border: 2px solid } .b { height: 20px } .t { height: 70px }</style>)html"
      u8R"html(<div id=m class=m><div id=a class=b></div><div id=b class=b></div><div id=c class=t></div><div id=d class=b></div><div id=e class=b></div></div>)html");
    // Forced breaks, and blocks that don't break, pushed to the next column.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>.m { width: 200px; columns: 2 } .b { height: 20px }</style>)html"
      u8R"html(<div id=m class=m><div id=a class=b></div><div id=b style="break-inside: avoid; height: 30px"></div><div id=c class=b style="break-before: column"></div></div>)html"
      u8R"html(<div id=n class=m><div id=d class=b style="break-after: column; margin-bottom: 10px"></div><div id=e class=b></div><div id=f class=b></div><div id=g class=b></div></div>)html");
    // Columns filled to a height, sized by their width, and limited by a maximum height.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>.b { height: 30px }</style>)html"
      u8R"html(<div id=m style="width: 300px; height: 60px; columns: 3; column-fill: auto"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div></div>)html"
      u8R"html(<div id=n style="width: 300px; column-width: 80px; column-gap: normal"><div id=d class=b></div><div id=e class=b></div><div id=f class=b></div></div>)html"
      u8R"html(<div id=o style="width: 300px; columns: 4 100px; max-height: 40px"><div id=g class=b></div><div id=h class=b></div><div id=i class=b></div></div>)html");
    // Unbreakable boxes at the top of the blocks they're in take them along to the next column.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>.m { width: 200px; columns: 2 } .b { height: 25px }</style>)html"
      u8R"html(<div id=m class=m><div id=a class=b></div><div id=w><div id=x style="height: 40px; overflow: auto"></div><div id=y class=b></div></div><div id=z class=b></div></div>)html");
  }

  TEST_CASE("BlockLayout: spanners in multi-column containers match the render tree",
            "[Layout][BlockLayout][css-multicol-1:column-span]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans"; orphans: 1; widows: 1 } .m { width: 300px; columns: 3 } )html"
      u8R"html(.b { height: 30px } .s { column-span: all; height: 25px; margin: 10px 0 } p { margin: 6px 0 }</style>)html";
    // Between blocks, its margins kept, and with blocks and text around it.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><div id=a class=b></div><div id=b class=b></div><div id=s class=s></div><div id=c class=b></div><div id=d class=b style="height: 90px"></div></div>)html"
        u8R"html(<div id=n class=m><p id=e>Text before the spanner, long enough to fill some lines in each column.</p><h2 id=t class=s style="height: auto">Spanning heading</h2><p id=f>And text after it, over a few lines in the columns.</p></div>)html");
    // First, last, one after another, and in a block in the flow.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><div id=s class=s></div><div id=a class=b></div><div id=b class=b></div></div>)html"
        u8R"html(<div id=n class=m><div id=c class=b></div><div id=d class=b></div><div id=t class=s></div></div>)html"
        u8R"html(<div id=o class=m><div id=e class=b></div><div id=u class=s></div><div id=v class=s style="margin-top: 20px"></div><div id=f class=b></div></div>)html"
        u8R"html(<div id=p class=m><div id=w style="margin: 9px 0"><div id=g class=b></div><div id=x class=s></div><div id=h class=b></div></div></div>)html");
    // Below floats in the flow, with forced breaks, and filling the height given.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><div id=a class=b style="float: left; width: 40px; height: 72px"></div><div id=b class=b></div><div id=s class=s></div><div id=c class=b></div></div>)html"
        u8R"html(<div id=n class=m><div id=d class=b></div><div id=e class=b style="break-before: column"></div><div id=t class=s></div><div id=f class=b></div></div>)html"
        u8R"html(<div id=o class=m style="height: 200px; column-fill: auto"><div id=g class=b></div><div id=u class=s></div><div id=h class=b style="height: 200px"></div></div>)html"
        u8R"html(<div id=p class=m><div id=i class=b></div><div id=v class=s></div><div id=j class=b style="height: 20px"></div><div id=k class=b style="height: 80px; break-before: column"></div></div>)html");
    // Inside inline boxes, with blocks around it there paginated as blocks.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><span id=a>Text before <div id=b class=b style="height: 32px"></div>more text<div id=s class=s></div>and after it</span></div>)html"
        u8R"html(<div id=n class=m><span id=c>Text <div id=d class=b style="height: 45px"></div><div id=e class=b style="height: 45px"></div>after<div id=f class=b style="height: 45px"></div></span></div>)html"
        u8R"html(<div id=o class=m><span id=g><div id=h class=b style="height: 45px"><div id=i style="height: 20px"></div><div id=j style="height: 20px"></div></div><div id=k class=b style="height: 45px; break-inside: avoid"></div></span>)html"
        u8R"html(<div id=l class=b style="height: 45px"></div></div>)html");
  }

  TEST_CASE("BlockLayout: floats and positioned boxes in columns match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 } )html"
      u8R"html(.b { height: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("abspos")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="position: relative"><div id=a class=b></div><div id=b class=b></div><div id=x style="position: absolute; top: 10px; left: 10px; width: 20px; height: 20px"></div><div id=c class=b></div>)html"
          u8R"html(<div id=r class=b style="position: relative"><div id=y style="position: absolute; top: 5px; left: 5px; width: 10px; height: 10px"></div></div><div id=d class=b></div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: multi-column containers in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-multicol-1][css-writing-modes-4]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { height: 300px; columns: 3 } )html"
      u8R"html(.b { width: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("vertical-rl")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-rl"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div><div id=d class=b style="width: 48px"></div></div>)html");
    }
    SECTION("vertical-lr")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-lr"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div><div id=d class=b style="width: 48px"></div></div>)html");
    }
    SECTION("text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-rl"><p id=p>Text in vertical columns, long enough to break into a few of them.</p></div>)html"
          u8R"html(<div id=n class=m style="writing-mode: vertical-lr"><p id=q>Text in vertical columns, long enough to break into a few of them.</p></div>)html");
    }
    SECTION("spanners")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-rl"><div id=a class=b></div><div id=b class=b></div><div id=s style="column-span: all; width: 20px; margin: 0 6px"></div><div id=c class=b></div><p id=p>Text after the spanner.</p></div>)html");
    }
  }

  TEST_CASE("BlockLayout: multi-column containers' sizes and overflow match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    // Shrinking to fit, their columns' content widths make theirs; scrolling, their auto scrollbars lay
    // them out afresh; right to left, their flow starts at the right; and margins at column boundaries are
    // truncated (#c).
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans"; orphans: 1; widows: 1 } .b { height: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m style="float: left; columns: 3; column-gap: 10px"><p id=p style="margin: 0">Some words to size by</p><div id=a style="width: 50px" class=b></div></div>)html"
          u8R"html(<div id=n style="display: inline-block; columns: 80px 2"><p id=q style="margin: 0">Some words to size by</p></div>)html"
          u8R"html(<div id=o style="position: absolute; top: 200px; columns: 2"><p id=r>Words</p><div id=c style="width: 120px" class=b></div></div>)html");
    }
    SECTION("overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m style="width: 300px; columns: 3; height: 50px; overflow: auto; column-fill: auto"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div><div id=d class=b></div><div id=e class=b></div><div id=f class=b></div><div id=g class=b></div></div>)html"
          u8R"html(<div id=n style="width: 300px; columns: 2; overflow: hidden; max-height: 40px"><div id=h class=b></div><div id=i class=b></div><div id=j class=b></div><div id=k class=b></div></div>)html"
          u8R"html(<div id=o style="width: 300px; columns: 2; direction: rtl"><div id=l class=b></div><div id=q class=b style="width: 50px"></div><div id=r class=b></div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: floats and size containment in columns match the render tree",
            "[Layout][BlockLayout][css-multicol-1][css-contain-2]")
  {
    // Floats across column boundaries and first in the flow; a box with size containment pushed past a
    // boundary, which then makes the columns taller to fit it where it was.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 } .b { height: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b></div><div id=f style="float: left; width: 30px; height: 45px"></div><p id=p>Text beside the float, over a few lines of it to wrap.</p><div id=g style="float: right; width: 30px; height: 25px"></div><div id=b class=b></div></div>)html");
    }
    SECTION("first child float")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=f style="float: left; width: 30px; height: 81px"></div><div id=a class=b></div><div id=b class=b></div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: column sets and spanners in particular cases match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    // Blocks holding spanners laid out again, margins at placeholders and through empty spanners, spanners
    // overflowing, blocks paginated inside inline boxes, size containment over overflow and twice, lines
    // taller than a vertical column, content widths of columns, and widows.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 } )html"
      u8R"html(.b { height: 30px } .s { column-span: all; height: 25px; margin: 10px 0 } p { margin: 6px 0 }</style>)html";
    SECTION("relayout")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b></div><div id=w><p id=p style="margin: 20px 0 0">Text that wraps over several lines in the first column set, before the spanner in its block.</p><div id=s class=s></div></div><div id=c class=b></div></div>)html");
    }
    SECTION("empty spanner")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b></div><div id=s style="column-span: all; margin: 10px 0 20px"></div><div id=c class=b></div></div>)html");
    }
    SECTION("overflowing spanner")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="overflow: auto; height: 120px"><div id=a class=b></div><div id=s class=s style="width: 400px"></div><div id=c class=b></div></div>)html");
    }
    SECTION("inline margins")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="height: 50px; column-fill: auto"><span id=g>Text<br>more<div id=h class=b style="margin-top: 15px"></div>after</span></div>)html");
    }
    SECTION("contained twice")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b style="height: 20px"></div><div id=c style="contain: size; height: 45px"></div><div id=b class=b style="height: 25px"></div><div id=d style="contain: size; height: 35px"></div><div id=e class=b></div></div>)html");
    }
    SECTION("contained text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="height: 60px"><p id=p>Text over a good few lines in the columns, more than fit in them all.</p><div id=c style="contain: size; height: 50px"></div><p id=q>More text after the contained box, over lines.</p></div>)html");
    }
    SECTION("min-content width")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m style="width: min-content; column-width: 50px">Supercalifragilistic</div><div id=n style="width: min-content; columns: 2; column-gap: 7px">Supercalifragilistic</div><div id=o style="width: max-content; column-width: 200px">Short</div>)html");
    }
    SECTION("pushed in an inline box")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b style="height: 20px"></div><div id=w><span id=g><div id=h style="height: 40px; break-inside: avoid"></div></span></div><div id=c class=b></div></div>)html");
    }
    SECTION("contained shortages")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b style="height: 25px"></div><div id=c style="contain: size; height: 40px"></div><div id=b class=b style="height: 15px"></div><div id=d style="contain: size; height: 40px"></div><div id=e class=b style="height: 35px"></div><div id=f style="contain: size; height: 40px"></div></div>)html");
    }
    SECTION("widows")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="height: 60px; column-fill: auto; widows: 2"><span id=g>one<br>two<br><div id=h style="height: 15px"></div>three<br>four</span></div>)html");
    }
  }

  TEST_CASE("BlockLayout: size containment matches the render tree", "[Layout][BlockLayout][css-contain-2]")
  {
    // A size-contained box is sized as if it were empty, or as its contain-intrinsic-size says, its
    // content still laid out in it.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="contain: size; border: 1px solid">text<div style="height: 40px"></div></div><div id=b style="contain: size; contain-intrinsic-size: 100px 30px; padding: 4px">text</div><div id=c style="contain: size; min-height: 10px; height: 25px">x</div>after)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; contain: size; border: 1px solid">wide text here</div><div id=b style="float: left; contain: size; contain-intrinsic-size: 60px 20px">wide text here</div><div id=c style="float: left; contain: inline-size; border: 1px solid">wide text here</div><div id=d style="float: left; contain: inline-size; contain-intrinsic-width: 50px">wide text here</div><span id=e style="display: inline-block; contain: size">ib</span><div id=f style="width: max-content; contain: size; contain-intrinsic-size: 70px 10px">t</div>)html");
    }
    SECTION("columns")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; contain: size; columns: 3; column-width: 40px">text</div><div id=b style="float: left; contain: size; columns: 2; contain-intrinsic-size: 90px 30px">text</div>)html");
    }
    SECTION("flex")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; contain: size; border: 1px solid"><div style="height: 30px">item</div></div><div id=b style="display: inline-flex; contain: size; contain-intrinsic-size: 80px 25px"><div>item</div></div><div id=c style="display: flex"><div id=d style="contain: size">contained item</div><div>other</div></div>)html");
    }
    SECTION("grid")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: grid; contain: size; border: 1px solid"><div style="height: 30px">item</div></div><div id=b style="display: inline-grid; contain: size; contain-intrinsic-size: 80px 25px"><div>item</div></div><div id=c style="display: grid; contain: size; grid-template-rows: 20px auto"><div>a</div><div>b</div></div>)html");
    }
    SECTION("grid tracks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: inline-grid; contain: size; grid-template-columns: repeat(auto-fit, 30px); contain-intrinsic-size: 100px 40px"><div>a</div></div><div id=b style="display: grid; contain: size; grid-template-rows: 1fr 2fr; contain-intrinsic-size: auto 60px"><div>a</div><div>b</div></div><div id=c style="display: inline-grid; contain: inline-size; grid-template-columns: auto 1fr"><div>wide item text</div><div>b</div></div><div id=d style="float: left; display: grid; contain: size; grid-template-columns: repeat(auto-fill, minmax(20px, 1fr))"><div>x</div></div>)html");
    }
    SECTION("empty grids")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: inline-grid; contain: size; grid-template-columns: repeat(auto-fit, 30px)"><div>a</div></div><div id=b style="display: grid; contain: size; grid-template-rows: repeat(auto-fit, 20px)"><div>a</div></div><div id=c style="display: inline-grid; contain: size; grid-template-columns: 1fr 2fr"><div>first item</div><div>second</div></div><div id=d style="display: inline-grid; contain: size; contain-intrinsic-size: 100px 20px; grid-template-columns: 30px 30px; column-gap: 15px"><div>a</div><div>b</div></div>)html");
    }
    SECTION("replaced without a ratio")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<img id=a style="contain: size; width: 100px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><img id=c style="contain: size; contain-intrinsic-size: 40px 20px; width: 100px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><img id=b style="contain: inline-size; height: 40px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC">)html");
    }
    SECTION("replaced and tables")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<img id=a style="contain: size" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><img id=b style="contain: size; contain-intrinsic-size: 30px 20px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><table id=c style="contain: size; border: 1px solid"><tr><td>cell</td></tr></table>)html");
    }
    SECTION("vertical")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; contain: size; contain-intrinsic-size: 30px 60px; float: left">vertical</div><div id=b style="writing-mode: vertical-rl; contain: inline-size; float: left">vertical text</div>)html");
    }
  }

  TEST_CASE("BlockLayout: a size-contained grid sizes its rows in its content height",
            "[Layout][BlockLayout][css-contain-2]")
  {
    // Its rows are sized again in the height its containment gives its content, 40px. (The render tree
    // sizes them in that height with its border and padding added, 46px; KNOWN-ISSUES.md.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" }</style>)html"
      u8R"html(<div style="display: grid; contain: size; contain-intrinsic-size: auto 40px; padding: 3px">)html"
      u8R"html(<div>a</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x46\n"
             u8"    body at (0,0) size 800x46\n"
             u8"      div at (0,0) size 800x46\n"
             u8"        div at (3,3) size 794x40\n"
             u8"          line at (0,0) size 794x20\n"
             u8"            \"a\" at (0,1) size 8.890625x17\n");
  }

  TEST_CASE("BlockLayout: text fields match the render tree", "[Layout][BlockLayout][html-text-fields]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="Some text"><input id=b size=5 value="Longer than its size"><input id=c><input id=d type=password value="secret">)html");
    }
    SECTION("sized inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="x" style="height: 60px; width: 120px"><input id=b value="x" style="height: 8px"><input id=c value="x" style="display: block; padding: 5px 9px; border: 3px solid"><input id=d value="x" style="width: 50%; box-sizing: border-box"><input id=e value="x" style="font-size: 24px; line-height: 40px">)html");
    }
    SECTION("placeholders")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a placeholder="A placeholder"><input id=b placeholder="Tall" style="height: 50px"><textarea id=c placeholder="Area placeholder"></textarea>)html");
    }
    SECTION("containers")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a type=search value="query"><input id=b type=number value="12"><input id=c type=number value="12" style="height: 50px"><input id=d type=search value="q" style="height: 10px">)html");
    }
    SECTION("text areas")
    {
      CheckBlockLayoutMatchesRenderTree(utf8_string(style) + u8R"html(<textarea id=a>one
two</textarea><textarea id=b rows=4 cols=10>one two three four five six</textarea><textarea id=c style="width: 90px; height: 50px">a b c d e f g h i j k l m n o p q r s t u v w x y z</textarea><textarea id=d style="overflow: scroll">x</textarea><textarea id=e style="overflow: hidden" wrap=off>one long line of text in it</textarea>)html");
    }
    SECTION("field sizing")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="fits" style="field-sizing: content"><textarea id=b style="field-sizing: content">a
b
c</textarea><input id=c placeholder="holds a place" style="field-sizing: content">)html");
    }
    SECTION("text fields in context")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex"><input id=b value="x"><input id=c value="y" style="flex: 1"></div><div id=d style="float: left"><input id=e size=8></div><div id=f>text <input id=g value="base" style="font-size: 24px"> after <textarea id=h rows=2 cols=6>t</textarea></div>)html");
    }
    SECTION("block-level text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="x" style="display: block; margin: 0 auto"><textarea id=b style="display: block; margin-left: auto">y</textarea><input id=c value="z" style="display: flex"><input id=d value="w" style="display: inline-grid"><input id=e value="v" style="display: inline"><div style="display: inline-block"><textarea id=f style="display: block; height: 30px">u</textarea></div> after <div style="display: inline-block"><input id=g value="t" style="display: block; height: 40px"></div>)html");
    }
    SECTION("items and positioned text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div style="display: flex; flex-direction: column"><input id=a value="x"><input id=b value="y" style="align-self: center"></div><div style="display: grid; grid-template-columns: 200px 300px"><input id=c value="z"><textarea id=d>w</textarea><input id=e value="v" style="justify-self: end"></div><div style="position: relative; height: 90px"><input id=f value="u" style="position: absolute; left: 10px; right: 10px"><textarea id=g style="position: absolute; top: 30px; right: 5px">t</textarea></div><table><tr><td><input id=h value="s" style="width: 100%"></td><td>cell text</td></tr></table>)html");
    }
    SECTION("text field attributes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a disabled value="off"><input id=b readonly value="read"><input id=c type=number min=1 max=1000 step=0.5 value="5"><input id=d type=number step=any value="6"><input id=e type=search size=12 value="find"><input id=f type=email value="a@b.c"><input id=g type=password value="p&eacute;ss"><input id=h type=search placeholder="Search for">)html");
    }
    SECTION("text field limits")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a value="x" style="min-width: 300px"><input id=b value="x" style="max-width: 50px"><input id=c value="x" style="min-height: 70px"><textarea id=d style="max-height: 20px; width: calc(100px + 10%)">x</textarea><textarea id=f style="contain: inline-size; contain-intrinsic-width: 70px">x</textarea><input id=g value="x" style="padding: 5%; width: 50%">)html");
    }
    SECTION("right to left text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div dir=rtl><input id=a value="abc"><input id=b placeholder="hold" type=search><textarea id=c rows=2 cols=9>one two three four five six seven</textarea><textarea id=d placeholder="area"></textarea></div>)html");
    }
    SECTION("editing hosts")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a contenteditable></div><div id=b contenteditable style="display: inline-block; width: 30px; padding: 4px; background: #eee"></div> text <div id=c contenteditable style="display: flex; padding: 3px"></div><div id=d contenteditable style="display: grid"></div><div id=e contenteditable> </div><table contenteditable><tr><td id=f></td><td>x</td></tr></table><div id=g contenteditable style="margin: 20px 0">filled</div>)html");
    }
    SECTION("overflowing text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="overflow: auto; width: 200px; height: 30px"><input id=b type=number value=1 style="height: 4px; border: 0; padding: 0; margin-top: 24px"></div><div id=e style="overflow: auto; width: 60px; height: 50px"><input id=f placeholder="A long placeholder" style="width: 40px; border: 0; padding: 0"></div>)html");
    }
    SECTION("statically positioned text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div>text <input id=a value="x" style="position: absolute"> after</div><div style="height: 40px">text <input id=b value="x" style="position: absolute; display: inline-flex"> after</div><div style="height: 40px">text <textarea id=c style="position: absolute; display: grid">y</textarea> after</div>)html");
    }
    SECTION("vertical placeholders")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div style="writing-mode: vertical-rl"><input id=a placeholder="hold"><textarea id=b placeholder="area" rows=2 cols=9></textarea><input id=c type=search placeholder="find"></div>)html");
    }
    SECTION("tall placeholders")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>.t::placeholder { font-size: 30px; line-height: 50px }</style><input id=a class=t placeholder="tall"><input id=b class=t type=search placeholder="tall"><textarea id=c class=t placeholder="tall" rows=1 cols=9></textarea>)html");
    }
    SECTION("empty editable cells")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<table contenteditable style="border-spacing: 0"><tr><td id=a></td><td id=b></td></tr></table><table><tr><td id=c></td></tr></table>)html");
    }
    SECTION("text fields in shrink-to-fit boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; width: min-content; border: 1px solid"><input id=b style="width: 50%"></div><div id=c style="float: left; width: min-content; border: 1px solid"><input id=d style="width: calc(30px + 10%)"></div><div id=e style="float: left; border: 1px solid"><textarea id=f style="width: 50%"></textarea></div><div id=g style="float: left; width: min-content; border: 1px solid"><input id=h size=4></div>)html");
    }
    SECTION("vertical text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl"><input id=b value="abc"><textarea id=c rows=3 cols=8>one two</textarea></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a text field's parts don't keep the sizes the render tree gave them",
            "[Layout][BlockLayout][html-text-fields]")
  {
    // The render tree's layout sets them in the style they share, which would hide a wrong size here.
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><input id=a type=search placeholder="hold" style="height: 8px">)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &input =
      Downcast<HTMLInputElement>(static_cast<Element &>(*fixture.Document->GetElementById(u8"a")));
    REQUIRE_FALSE(input.ContainerElement()->ExistingComputedStyle()->LogicalHeight().IsAuto());
    auto styleOf = [&](const Element &element) -> const css::ComputedStyle &
    {
      const auto *part = FindBlockLayoutFragment(fragments, tree, element);
      REQUIRE(part);
      return part->GeneratingBox->Style();
    };
    CHECK(styleOf(*input.ContainerElement()).LogicalHeight().IsAuto());
    CHECK(styleOf(*input.InnerBlockElement()).LogicalHeight().IsAuto());
    CHECK(styleOf(*input.InnerTextElement()).LogicalHeight().IsAuto());
    CHECK(styleOf(*input.PlaceholderElement()).LogicalWidth().IsAuto());
  }

  TEST_CASE("BlockLayout: buttons match the render tree", "[Layout][BlockLayout][html-buttons]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a type=button value="Press me"> <input id=b type=submit> <input id=c type=reset> <input id=d type=button> <input id=e type=button value="two  spaces" style="text-transform: uppercase">)html");
    }
    SECTION("buttons")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a>Text</button> <button id=b><b id=c>Bold</b> and <i id=d>more</i></button> <button id=e></button> <button id=f> </button> <button id=g>one<br>two</button>)html");
    }
    SECTION("sized")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a style="height: 60px; width: 120px">Mid</button> <button id=b style="height: 8px">Low</button> <button id=c style="width: 40px">several words wrap</button> <input id=d type=button value="Narrow button" style="width: 40px"> <button id=e style="min-height: 50px">Min</button> <button id=f style="height: 50px"></button>)html");
    }
    SECTION("block content")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a><div id=b>One</div><div id=c style="margin: 5px">Two</div></button> <button id=d><div id=e style="width: 50%; height: 50%">Half</div></button> <button id=f style="height: 80px; width: 90px"><div id=g style="height: 50%; background: red">Half</div></button> <button id=h>a<div id=i>b</div>c</button>)html");
    }
    SECTION("displays without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>button, input { appearance: none }</style>x <button id=a0 style="displa)html"
          u8R"html(y: inline">inline</button><input id=b0 type=button value="inline" style="displ)html"
          u8R"html(ay: inline"> <button id=a1 style="display: inline-table">inline-table</button>)html"
          u8R"html(<input id=b1 type=button value="inline-table" style="display: inline-table"> <)html"
          u8R"html(button id=a2 style="display: table">table</button><input id=b2 type=button val)html"
          u8R"html(ue="table" style="display: table"> <button id=a3 style="display: list-item">li)html"
          u8R"html(st-item</button><input id=b3 type=button value="list-item" style="display: lis)html"
          u8R"html(t-item"> <button id=a4 style="display: table-cell">table-cell</button><input i)html"
          u8R"html(d=b4 type=button value="table-cell" style="display: table-cell"> <button id=a5)html"
          u8R"html( style="display: flex">flex</button><input id=b5 type=button value="flex" styl)html"
          u8R"html(e="display: flex"> <button id=a6 style="display: inline-grid">inline-grid</but)html"
          u8R"html(ton><input id=b6 type=button value="inline-grid" style="display: inline-grid">)html"
          u8R"html( <button id=a7 style="display: flow-root">flow-root</button><input id=b7 type=)html"
          u8R"html(button value="flow-root" style="display: flow-root">)html");
    }
    SECTION("floats and positioned boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a style="width: 120px"><span id=b style="float: left; width: 20px; height: 30px"></span>By it</button> <button id=c style="position: relative; width: 90px; height: 50px">In<span id=d style="position: absolute">st</span><span id=e style="position: absolute; right: 0; bottom: 0">ab</span></button>)html");
    }
    SECTION("in blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a style="display: block">Block</button><input id=b type=button value=Block style="display: block; margin: 0 auto"><button id=c style="float: left">Float</button><button id=d style="display: block; width: 50%">Half</button><div id=e><button id=f style="display: block">In</button></div><button id=g style="position: absolute; left: 200px">Abs</button>)html");
    }
    SECTION("displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(x <button id=a style="display: inline">inline</button> <button id=b style="display: inline-flex">a<span id=c>b</span></button> <button id=d style="display: inline-grid">a<span id=e>b</span></button> <button id=f style="display: table">table</button> <button id=g style="display: list-item">item</button> <input id=h type=button value=flex style="display: flex"> <input id=i type=button value=grid style="display: inline-grid">)html");
    }
    SECTION("items")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; height: 60px"><button id=b>Item</button><button id=c style="flex: 1">Grown</button><input id=d type=button value="Aligned" style="align-self: center"></div><div id=e style="display: grid; grid-template-columns: 100px 100px; grid-auto-rows: 50px"><button id=f>Item</button><input id=g type=button value="Item"></div><div id=h style="display: inline-flex; align-items: baseline; font-size: 30px">x<button id=i>Base</button></div>)html");
    }
    SECTION("vertical")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; height: 200px">text <button id=b>Upright</button> <button id=c style="width: 60px; height: 90px">Mid</button> <input id=d type=button value=in></div><p>text <button id=e style="writing-mode: vertical-lr">orth</button> <button id=f style="writing-mode: horizontal-tb; direction: rtl; width: 90px">rtl</button>)html");
    }
    SECTION("containment and overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a style="contain: layout">Lay</button> <button id=b style="contain: size; width: 50px">Size</button> <button id=c style="overflow: hidden; height: 12px">Hid</button> <button id=d style="overflow: scroll; width: 60px; height: 60px">Scroll and more words</button> <input id=e type=button value="Hidden" style="overflow: hidden; width: 30px"> <button id=f style="content-visibility: hidden">None</button>)html");
    }
    SECTION("line heights and trimming")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <button id=a style="line-height: 50px">Tall</button> <button id=b style="text-box: trim-both cap alphabetic; line-height: 40px">Trim</button> <button id=c style="vertical-align: middle; font-size: 24px">Middle</button> <button id=d style="vertical-align: top">Top</button> <button id=e style="padding: 11.5px 3.25px; margin: 2.5px"></button>)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; border: 1px solid"><button id=b>Some words</button></div><div id=c style="float: left; width: min-content; border: 1px solid"><button id=d>Some words</button><input id=e type=button value="Some words"></div><table id=f><tr><td id=g><button id=h style="width: 100%">Cell</button></td></tr></table>)html");
    }
    SECTION("nested controls")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<button id=a><input id=b size=4 value=in></button> <button id=c><span id=d style="display: inline-block; height: 30px; width: 10px"></span></button> <button id=e><table id=f><tr><td id=g>1</td></tr></table></button>)html");
    }
    SECTION("first letters and lines")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>.l::first-letter { font-size: 30px } .f::first-line { font-size: 24px } .n::before { content: "[" } .n::after { content: "]" }</style><button id=a class=l>Letter</button> <input id=b class=l type=button value=Letter> <button id=c class=f style="width: 60px">first line and more</button> <div id=d class=l><button id=e>Not</button> this</div> <button id=f class=n>gen</button> <input id=g class=n type=button value=gen> <div id=h class=f><button id=i>In</button> line</div>)html");
    }
  }

  TEST_CASE("BlockLayout: the baselines of items match the render tree",
            "[Layout][BlockLayout][css-align-3][html-buttons]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("last baselines of tables")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c><table i)html"
          u8R"html(d=b><tr><td>1<br>2</td></tr><tr><td style="">3</td><td>4<br>5</td></tr></table)html"
          u8R"html(></div><div id=z style="font-size: 40px; line-height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c><table i)html"
          u8R"html(d=b><tr><td>1<br>2</td></tr><tr><td style="vertical-align: baseline">3</td><td)html"
          u8R"html(>4<br>5</td></tr></table></div><div id=z style="font-size: 40px; line-height: )html"
          u8R"html(90px">x</div></div>)html");
    }
    SECTION("last baselines of tables in grids")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: grid; grid-auto-flow: column; align-items: last base)html"
          u8R"html(line"><div id=c><table id=b><tr><td>1<br>2</td></tr><tr><td style="">3</td><td)html"
          u8R"html(>4<br>5</td></tr></table></div><div id=z style="font-size: 40px; line-height: )html"
          u8R"html(90px">x</div></div>)html");
    }
    SECTION("last baselines of row groups")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=b><tfoot)html"
          u8R"html(><tr><td>f</td></tr></tfoot><tr><td rowspan=2>1</td><td>a</td></tr><tr><td>b</)html"
          u8R"html(td></tr></table><div id=z style="font-size: 40px; line-height: 90px">x</div></)html"
          u8R"html(div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=c><tr><t)html"
          u8R"html(d rowspan=2 style="vertical-align: bottom; padding-bottom: 0">1</td><td>a</td>)html"
          u8R"html(</tr><tr><td style="padding-bottom: 9px">b</td></tr></table><div id=z style="f)html"
          u8R"html(ont-size: 40px; line-height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=d><tr><t)html"
          u8R"html(d>1</td></tr><tr><td></td></tr></table><div id=z style="font-size: 40px; line-)html"
          u8R"html(height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=e><tr><t)html"
          u8R"html(d>1</td></tr><tbody></tbody></table><div id=z style="font-size: 40px; line-hei)html"
          u8R"html(ght: 90px">x</div></div>)html");
    }
    SECTION("baselines with layout containment")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: baseline"><div id=b style="contai)html"
          u8R"html(n: layout">a<br>b</div><div id=z style="font-size: 40px; line-height: 90px">x<)html"
          u8R"html(/div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c style="c)html"
          u8R"html(ontain: layout">a<br>b</div><div id=z style="font-size: 40px; line-height: 90p)html"
          u8R"html(x">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=d><div sty)html"
          u8R"html(le="contain: layout">a<br>b</div></div><div id=z style="font-size: 40px; line-)html"
          u8R"html(height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: baseline"><table id=e style="cont)html"
          u8R"html(ain: layout"><tr><td>1</td></tr></table><div id=z style="font-size: 40px; line)html"
          u8R"html(-height: 90px">x</div></div>)html");
    }
    SECTION("baselines at fractional positions")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: baseline"><div id=b><div style="m)html"
          u8R"html(argin-top: 5.7px">a<br>b</div></div><div id=z style="font-size: 40px; line-hei)html"
          u8R"html(ght: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c><div sty)html"
          u8R"html(le="padding-top: .1px"><div style="margin-top: 5.7px">a<br>b</div></div></div>)html"
          u8R"html(<div id=z style="font-size: 40px; line-height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<table id=d><tr><td style="vertical-align: baseline"><div style="padding-top: )html"
          u8R"html(3.6px"><div>a</div></div></td><td style="vertical-align: baseline; font-size: )html"
          u8R"html(30px">b</td></tr></table>)html");
    }
    SECTION("last baselines of tall text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><input id=b value=)html"
          u8R"html(x style="height: 60px"><input id=c type=search value=x style="height: 50px"><d)html"
          u8R"html(iv style="font-size: 40px; line-height: 90px">x</div></div>)html");
    }
    SECTION("last baselines of controls")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><textarea id=b row)html"
          u8R"html(s=3>a
b</textarea><input id=c value=x><button id=d>a<br>b</button><button id=e)html"
          u8R"html(><table><tr><td>1</td></tr></table></button><div id=z style="font-size: 40px; )html"
          u8R"html(line-height: 90px">x</div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: checkboxes and radio buttons match the render tree",
            "[Layout][BlockLayout][html-checkables]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("inline")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox> <input id=b type=radio checked> more)html");
    }
    SECTION("sized")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox style="width: 30px; height: 40px"> <input id=b )html"
          u8R"html(type=radio style="width: 20.5px; height: 20.7px; margin: 1.3px 5px"> <input id)html"
          u8R"html(=c type=checkbox style="padding: 5px; border: 3px solid"> <input id=d type=rad)html"
          u8R"html(io style="zoom: 2"> <input id=e type=checkbox style="min-height: 25px">)html");
    }
    SECTION("aligned")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox style="vertical-align: middle"> <input id=b typ)html"
          u8R"html(e=radio style="vertical-align: top"> <input id=c type=checkbox style="vertical)html"
          u8R"html(-align: 5px; margin: 0"> <span id=d style="display: inline-block"><input id=e )html"
          u8R"html(type=checkbox style="display: block"></span>)html");
    }
    SECTION("without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <input id=a type=checkbox style="appearance: none"> <input id=b type=radi)html"
          u8R"html(o style="appearance: none; width: 20px; height: 20px; border: 1px solid"> <inp)html"
          u8R"html(ut id=c type=checkbox style="appearance: none; display: inline-flex; width: 15)html"
          u8R"html(px; height: 15px">)html");
    }
    SECTION("in context")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<input id=a type=checkbox style="display: block"><input id=b type=radio style=)html"
          u8R"html("float: left">by <div id=c style="display: flex"><input id=d type=checkbox><la)html"
          u8R"html(bel id=e>Label</label></div><div id=f style="display: flex; align-items: basel)html"
          u8R"html(ine"><input id=g type=radio>text</div><div id=h style="display: grid"><input i)html"
          u8R"html(d=i type=checkbox></div><input id=j type=checkbox style="position: absolute; l)html"
          u8R"html(eft: 90px">)html");
    }
    SECTION("in vertical text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; height: 90px">text <input id=b typ)html"
          u8R"html(e=checkbox> <input id=c type=radio style="width: 20px"></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a checkbox without an appearance sits on its text's baseline",
            "[Layout][BlockLayout][html-checkables]")
  {
    // The render tree puts its bottom margin edge there.
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      input { appearance: none; margin: 0 0 9px; font: inherit }
      input::before { content: "text" }
      span { display: inline-block }
      </style><div id=a><input id=b type=checkbox><span id=c>text</span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *checkbox = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"b"));
    REQUIRE(checkbox);
    REQUIRE(checkbox->Lines.size() == 1u);
    const auto *text = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"c"));
    REQUIRE(text);
    CHECK(checkbox->BorderBoxRect.Y().ToFloat() == text->BorderBoxRect.Y().ToFloat());
  }

  TEST_CASE("BlockLayout: drop-down menus match the render tree", "[Layout][BlockLayout][html-menu-lists]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("menus")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a><option>One<option selected>Second option<option>3</select> )html"
          u8R"html(<select id=b><option>x</select> <select id=c></select> <select id=d><option></)html"
          u8R"html(select> <select id=e><optgroup label=Group><option>In a group</optgroup></sele)html"
          u8R"html(ct> <select id=f disabled><option>  spaces  </select>)html");
    }
    SECTION("sized")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="width: 60px"><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> <select id=b style="height: 50px"><option>One<option selec)html"
          u8R"html(ted>Second option<option>3</select> <select id=c style="height: 10px"><option>)html"
          u8R"html(One<option selected>Second option<option>3</select> <select id=d style="paddin)html"
          u8R"html(g: 5px 9px; border-width: 4px"><option>One<option selected>Second option<optio)html"
          u8R"html(n>3</select> <select id=e style="font-size: 24px"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select> <select id=f style="zoom: 2"><option>z</select)html"
          u8R"html(> <select id=g style="min-width: 150px; max-height: 15px"><option>m</select>)html");
    }
    SECTION("option text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a style="text-transform: uppercase"><option>One<option selected>Sec)html"
          u8R"html(ond option<option>3</select> <select id=b><option label="A longer label">x</se)html"
          u8R"html(lect> <select id=c><option>wide wide wide wide wide wide wide wide wide wide w)html"
          u8R"html(ide wide </select> <select id=d style="field-sizing: content"><option>long lon)html"
          u8R"html(g long<option selected>s</select> <select id=e style="field-sizing: content"><)html"
          u8R"html(/select> <select id=f style="letter-spacing: 3px"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select>)html");
    }
    SECTION("without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="appearance: none"><option>One<option selected>Second )html"
          u8R"html(option<option>3</select> <select id=b style="appearance: none; border: 0"></se)html"
          u8R"html(lect> <select id=c style="background: #cde"><option>One<option selected>Second)html"
          u8R"html( option<option>3</select> <select id=d style="align-items: start; height: 50px)html"
          u8R"html("><option>One<option selected>Second option<option>3</select> <select id=e sty)html"
          u8R"html(le="align-items: end; height: 50px"><option>One<option selected>Second option<)html"
          u8R"html(option>3</select> <select id=f style="appearance: none; display: inline"><opti)html"
          u8R"html(on>One<option selected>Second option<option>3</select>)html");
    }
    SECTION("directions")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a dir=rtl><option>One<option selected>Second option<option>3</selec)html"
          u8R"html(t> <select id=b style="width: 200px"><option dir=rtl>One (1)</select> <select )html"
          u8R"html(id=c dir=rtl style="width: 200px"><option dir=ltr>One (1)</select> <select id=)html"
          u8R"html(d style="width: 200px"><option style="unicode-bidi: bidi-override; direction: )html"
          u8R"html(rtl">abc</select>)html");
    }
    SECTION("in blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a style="display: block"><option>One<option selected>Second option<)html"
          u8R"html(option>3</select><select id=b style="float: right"><option>One<option selected)html"
          u8R"html(>Second option<option>3</select><div id=c><select id=d style="display: block; )html"
          u8R"html(width: 50%"><option>One<option selected>Second option<option>3</select></div><)html"
          u8R"html(span id=e style="display: inline-block"><select id=f style="display: block"><o)html"
          u8R"html(ption>One<option selected>Second option<option>3</select></span> text <select )html"
          u8R"html(id=g style="position: absolute; right: 0"><option>One<option selected>Second o)html"
          u8R"html(ption<option>3</select>)html");
    }
    SECTION("items")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; height: 50px"><select id=b><option>One<option )html"
          u8R"html(selected>Second option<option>3</select><select id=c style="flex: 1"><option>O)html"
          u8R"html(ne<option selected>Second option<option>3</select></div><div id=x0 style="disp)html"
          u8R"html(lay: flex; align-items: baseline; font-size: 30px">x<select id=y0><option>One<)html"
          u8R"html(option selected>Second option<option>3</select><select id=z0></select></div><d)html"
          u8R"html(iv id=x1 style="display: flex; align-items: last baseline; font-size: 30px">x<)html"
          u8R"html(select id=y1><option>One<option selected>Second option<option>3</select><selec)html"
          u8R"html(t id=z1></select></div><div id=g style="display: grid; grid-template-columns: )html"
          u8R"html(90px 1fr"><select id=h><option>One<option selected>Second option<option>3</sel)html"
          u8R"html(ect><select id=i><option>One<option selected>Second option<option>3</select></)html"
          u8R"html(div>)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=x0 style="float: left; width: auto; border: 1px solid"><select id=y0 s)html"
          u8R"html(tyle="width: auto"><option>One<option selected>Second option<option>3</select>)html"
          u8R"html(</div><div id=x1 style="float: left; width: min-content; border: 1px solid"><s)html"
          u8R"html(elect id=y1 style="width: auto"><option>One<option selected>Second option<opti)html"
          u8R"html(on>3</select></div><div id=x2 style="float: left; width: min-content; border: )html"
          u8R"html(1px solid"><select id=y2 style="width: 50%"><option>One<option selected>Second)html"
          u8R"html( option<option>3</select></div><div id=x3 style="float: left; width: min-conte)html"
          u8R"html(nt; border: 1px solid"><select id=y3 style="width: calc(20px + 10%)"><option>O)html"
          u8R"html(ne<option selected>Second option<option>3</select></div><div id=x4 style="floa)html"
          u8R"html(t: left; width: auto; border: 1px solid"><select id=y4 style="width: 50%"><opt)html"
          u8R"html(ion>One<option selected>Second option<option>3</select></div>)html");
    }
    SECTION("containment")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="contain: size"><option>One<option selected>Second opt)html"
          u8R"html(ion<option>3</select> <select id=b style="contain: inline-size"><option>One<op)html"
          u8R"html(tion selected>Second option<option>3</select> <select id=c style="contain: siz)html"
          u8R"html(e; contain-intrinsic-size: 90px 40px"><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> <select id=d style="contain: layout"><option>One<option se)html"
          u8R"html(lected>Second option<option>3</select>)html"
          u8R"html( <select id=e style="contain: layout; height: 30.6px"><option>1</select>)html");
    }
    SECTION("first lines and letters")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>.l::first-letter { font-size: 30px } .f::first-line { font-size: 24px })html"
          u8R"html( .g::before { content: "x" }</style><select id=a class="l f g"><option>One<opt)html"
          u8R"html(ion selected>Second option<option>3</select> <div id=b class=l><select id=c><o)html"
          u8R"html(ption>One<option selected>Second option<option>3</select> after</div><div id=d)html"
          u8R"html( class=f><select id=e><option>One<option selected>Second option<option>3</sele)html"
          u8R"html(ct> after</div>)html");
    }
    SECTION("vertical text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; height: 200px">text <select id=b><)html"
          u8R"html(option>One<option selected>Second option<option>3</select></div>)html");
    }
    SECTION("options outside a menu")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a>x<option>One</option><optgroup label=G><option>Two</option></optgrou)html"
          u8R"html(p>y</div>)html");
    }
    SECTION("base appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a style="appearance: base-select"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select> <select id=b style="appearance: base-select; w)html"
          u8R"html(idth: 200px"><button><b id=c>Own</b> content</button><option>One<option select)html"
          u8R"html(ed>Second option<option>3</select>)html");
    }
    SECTION("picker icons")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>select { appearance: base-select } #b::picker-icon { content: "a" "b"; )html"
          u8R"html(font-size: 30px } #c::picker-icon { content: none } #d::picker-icon { display:)html"
          u8R"html( none } #e::after { content: "z" } #f::picker-icon { content: "i"; border: 2px)html"
          u8R"html( solid; padding: 3px }</style><select id=b><option>One<option selected>Second )html"
          u8R"html(option<option>3</select> <select id=c><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> <select id=d><option>One<option selected>Second option<opt)html"
          u8R"html(ion>3</select> <select id=e><option>One<option selected>Second option<option>3)html"
          u8R"html(</select> <select id=f style="display: block"><option>One<option selected>Seco)html"
          u8R"html(nd option<option>3</select>)html");
    }
    SECTION("checkmarks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<style>select, select::picker(select) { appearance: base-select } select::pick)html"
          u8R"html(er(select) { display: block; position: static }</style><select id=a><option>On)html"
          u8R"html(e<option selected>Second option<option>3<optgroup label=G><option id=o>4</optg)html"
          u8R"html(roup></select>)html");
    }
  }

  TEST_CASE("BlockLayout: the client says how menus align their options",
            "[Layout][BlockLayout][html-menu-lists]")
  {
    for (auto isNatural : {false, true})
    {
      krys::web::tests::EditorFixture fixture(
        u8R"html(<style>select { width: 200px; font: 16px/20px "Liberation Sans" }</style><sele)html"
        u8R"html(ct><option>abc (1)</select> <select><option dir=rtl>abc (1)</select> <select><)html"
        u8R"html(option>&#x5d0;&#x5d1;&#x5d2; (1)</select> <select dir=rtl><option>abc (1)</sel)html"
        u8R"html(ect> <select dir=rtl><option dir=rtl>abc (1)</select> <select dir=rtl><option>)html"
        u8R"html(&#x5d0;&#x5d1;&#x5d2; (1)</select> )html",
        CreateUnique<BlockLayoutMenuClient>(isNatural));
      fixture.Document->View()->Resize({800, 600});
      CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    }
  }

  TEST_CASE("BlockLayout: list boxes match the render tree", "[Layout][BlockLayout][html-list-boxes]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("list boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple><option>One<option selected>Second option<option>3<)html"
          u8R"html(optgroup label="A group of options"><option>In it<option disabled>Off</optgrou)html"
          u8R"html(p><option>Six</select> <select id=b size=2><option>One<option selected>Second )html"
          u8R"html(option<option>3<optgroup label="A group of options"><option>In it<option disab)html"
          u8R"html(led>Off</optgroup><option>Six</select> <select id=c size=8><option>One<option )html"
          u8R"html(selected>Second option<option>3<optgroup label="A group of options"><option>In)html"
          u8R"html( it<option disabled>Off</optgroup><option>Six</select> <select id=d multiple><)html"
          u8R"html(/select> <select id=e multiple size=1><option>One<option selected>Second optio)html"
          u8R"html(n<option>3</select> after)html");
    }
    SECTION("list box sizes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple style="width: 60px"><option>One<option selected>Sec)html"
          u8R"html(ond option<option>3<optgroup label="A group of options"><option>In it<option d)html"
          u8R"html(isabled>Off</optgroup><option>Six</select> <select id=b multiple style="height)html"
          u8R"html(: 50.5px"><option>One<option selected>Second option<option>3<optgroup label="A)html"
          u8R"html( group of options"><option>In it<option disabled>Off</optgroup><option>Six</se)html"
          u8R"html(lect> <select id=c multiple style="padding: 5px 9px 7px; border-width: 4px; ma)html"
          u8R"html(rgin: 3px 0 4.5px"><option>One<option selected>Second option<option>3<optgroup)html"
          u8R"html( label="A group of options"><option>In it<option disabled>Off</optgroup><optio)html"
          u8R"html(n>Six</select> <select id=d multiple style="font-size: 24px"><option>One<optio)html"
          u8R"html(n selected>Second option<option>3</select> <select id=e multiple style="zoom: )html"
          u8R"html(2"><option>z</select> <select id=f multiple style="box-sizing: content-box; wi)html"
          u8R"html(dth: 50px; height: 40px"></select> <select id=g multiple style="min-width: 150)html"
          u8R"html(px; max-height: 25px"><option>m</select>)html");
    }
    SECTION("list box text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a multiple style="text-transform: uppercase"><option>One<option sel)html"
          u8R"html(ected>Second option<option>3<optgroup label="A group of options"><option>In it)html"
          u8R"html(<option disabled>Off</optgroup><option>Six</select> <select id=b multiple><opt)html"
          u8R"html(ion label="A longer label">x</select> <select id=c multiple style="field-sizin)html"
          u8R"html(g: content"><option>One<option selected>Second option<option>3<optgroup label=)html"
          u8R"html("A group of options"><option>In it<option disabled>Off</optgroup><option>Six</)html"
          u8R"html(select> <select id=d multiple style="field-sizing: content; width: 30%"><optio)html"
          u8R"html(n>One<option selected>Second option<option>3</select> <select id=e multiple st)html"
          u8R"html(yle="letter-spacing: 3px"><option>One<option selected>Second option<option>3</)html"
          u8R"html(select> <select id=f multiple dir=rtl><option>One<option selected>Second optio)html"
          u8R"html(n<option>3<optgroup label="A group of options"><option>In it<option disabled>O)html"
          u8R"html(ff</optgroup><option>Six</select>)html");
    }
    SECTION("list box styles")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple style="appearance: none"><option>One<option selecte)html"
          u8R"html(d>Second option<option>3<optgroup label="A group of options"><option>In it<opt)html"
          u8R"html(ion disabled>Off</optgroup><option>Six</select> <select id=b multiple style="d)html"
          u8R"html(isplay: inline"><option>One<option selected>Second option<option>3</select> <s)html"
          u8R"html(elect id=c multiple style="scrollbar-width: thin"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select> <select id=d multiple style="scrollbar-width: )html"
          u8R"html(none"><option>One<option selected>Second option<option>3</select> <select id=e)html"
          u8R"html( multiple style="display: inline-flex"><option>One<option selected>Second opti)html"
          u8R"html(on<option>3</select>)html");
    }
    SECTION("list boxes in blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<select id=a multiple style="display: block"><option>One<option selected>Secon)html"
          u8R"html(d option<option>3</select><select id=b multiple style="float: right"><option>O)html"
          u8R"html(ne<option selected>Second option<option>3</select><div id=c><select id=d multi)html"
          u8R"html(ple style="display: block; width: 50%"><option>One<option selected>Second opti)html"
          u8R"html(on<option>3</select></div><span id=e style="display: inline-block"><select id=)html"
          u8R"html(f multiple style="display: block"><option>One<option selected>Second option<op)html"
          u8R"html(tion>3</select></span> text <select id=g multiple style="position: absolute; r)html"
          u8R"html(ight: 0"><option>One<option selected>Second option<option>3</select>)html");
    }
    SECTION("list box items")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; height: 50px"><select id=b multiple><option>On)html"
          u8R"html(e<option selected>Second option<option>3</select><select id=c multiple style=")html"
          u8R"html(flex: 1"><option>One<option selected>Second option<option>3</select></div><div)html"
          u8R"html( id=x0 style="display: flex; align-items: baseline; font-size: 30px">x<select )html"
          u8R"html(id=y0 multiple><option>One<option selected>Second option<option>3</select></di)html"
          u8R"html(v><div id=x1 style="display: flex; align-items: last baseline; font-size: 30px)html"
          u8R"html(">x<select id=y1 multiple><option>One<option selected>Second option<option>3</)html"
          u8R"html(select></div><div id=x2 style="display: flex; align-items: center; font-size: )html"
          u8R"html(30px">x<select id=y2 multiple><option>One<option selected>Second option<option)html"
          u8R"html(>3</select></div><div id=g style="display: grid; grid-template-columns: 90px 1)html"
          u8R"html(fr"><select id=h multiple><option>One<option selected>Second option<option>3</)html"
          u8R"html(select><select id=i multiple><option>One<option selected>Second option<option>)html"
          u8R"html(3</select></div>)html");
    }
    SECTION("list boxes shrunk to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=x0 style="float: left; width: auto; border: 1px solid"><select id=y0 m)html"
          u8R"html(ultiple style="width: auto"><option>One<option selected>Second option<option>3)html"
          u8R"html(</select></div><div id=x1 style="float: left; width: min-content; border: 1px )html"
          u8R"html(solid"><select id=y1 multiple style="width: auto"><option>One<option selected>)html"
          u8R"html(Second option<option>3</select></div><div id=x2 style="float: left; width: min)html"
          u8R"html(-content; border: 1px solid"><select id=y2 multiple style="width: calc(60px + )html"
          u8R"html(10%)"><option>One<option selected>Second option<option>3</select></div><div id)html"
          u8R"html(=x3 style="float: left; width: auto; border: 1px solid"><select id=y3 multiple)html"
          u8R"html( style="width: 50%"><option>One<option selected>Second option<option>3</select)html"
          u8R"html(></div>)html");
    }
    SECTION("contained list boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(text <select id=a multiple style="contain: size"><option>One<option selected>S)html"
          u8R"html(econd option<option>3</select> <select id=b multiple style="contain: inline-si)html"
          u8R"html(ze"><option>One<option selected>Second option<option>3</select> <select id=c m)html"
          u8R"html(ultiple style="contain: size; contain-intrinsic-size: 90px 40px"><option>One<o)html"
          u8R"html(ption selected>Second option<option>3</select> <select id=d multiple style="co)html"
          u8R"html(ntain: layout"><option>One<option selected>Second option<option>3</select>)html");
    }
    SECTION("overflow around list boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="overflow: auto; width: 200px; height: 90px"><select id=b size)html"
          u8R"html(=2><option>One<option selected>Second option<option>3<optgroup label="A group )html"
          u8R"html(of options"><option>In it<option disabled>Off</optgroup><option>Six<option>One)html"
          u8R"html(<option selected>Second option<option>3<optgroup label="A group of options"><o)html"
          u8R"html(ption>In it<option disabled>Off</optgroup><option>Six<option>One<option select)html"
          u8R"html(ed>Second option<option>3<optgroup label="A group of options"><option>In it<op)html"
          u8R"html(tion disabled>Off</optgroup><option>Six</select></div><div id=c style="overflo)html"
          u8R"html(w: auto; width: 60px; height: 40px"><select id=d size=5><option>One<option sel)html"
          u8R"html(ected>Second option<option>3<optgroup label="A group of options"><option>In it)html"
          u8R"html(<option disabled>Off</optgroup><option>Six</select></div>)html");
    }
  }

  TEST_CASE("BlockLayout: boxes smaller than their scrollbars match the render tree",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    SECTION("blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: scroll; width: 6px; height: 30px; border: 1px sol)html"
        u8R"html(id; box-sizing: border-box; padding: 0">x</div><div style="overflow: scroll; w)html"
        u8R"html(idth: 30px; height: 7px; border: 1px solid; box-sizing: border-box; padding: 0)html"
        u8R"html(">x</div><div style="overflow: scroll; width: 9px; height: 9px; border: 1px so)html"
        u8R"html(lid; box-sizing: content-box; padding: 0">x</div><div style="overflow: scroll;)html"
        u8R"html( float: left; width: 6px; height: 6px; border: 1px solid; box-sizing: border-b)html"
        u8R"html(ox; padding: 1px">x</div><div style="overflow: scroll; display: inline-block; )html"
        u8R"html(width: 0; height: 0; border: 1px solid; box-sizing: border-box; padding: 2px">)html"
        u8R"html(x</div><div style="overflow: scroll; position: absolute; right: 0; width: 8px;)html"
        u8R"html( height: 8px; border: 1px solid; box-sizing: border-box; padding: 0">x</div><d)html"
        u8R"html(iv style="overflow: scroll; max-width: 8px; max-height: 5px; width: auto; heig)html"
        u8R"html(ht: auto; border: 1px solid; box-sizing: border-box; padding: 0">x</div><div s)html"
        u8R"html(tyle="overflow: scroll; max-width: 8px; max-height: 5px; width: auto; height: )html"
        u8R"html(auto; border: 1px solid; box-sizing: content-box; padding: 0">x</div><div styl)html"
        u8R"html(e="display: flex; width: 30px"><div style="overflow: scroll; width: 5px; heigh)html"
        u8R"html(t: 5px; box-sizing: border-box">x</div><div style="overflow: scroll; flex: 1">)html"
        u8R"html(y</div></div><div style="display: grid; grid: 9px / 7px 60px"><div style="over)html"
        u8R"html(flow: scroll; min-width: 0">x</div></div>)html");
    }
    SECTION("filling and beside floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a style="width: 9px"><div id=b class=s>x</div></div><div id=c style="width)html"
        u8R"html(: 60px"><div style="float: left; width: 50px; height: 20px"></div><div id=d cl)html"
        u8R"html(ass=s style="overflow-y: scroll">x</div></div><div id=e style="position: relat)html"
        u8R"html(ive; height: 60px"><div id=f class=s style="position: absolute; left: 0; right)html"
        u8R"html(: 0; width: auto; max-width: 7px; top: 0; height: 50%; max-height: 6px">x</div)html"
        u8R"html(></div>)html");
    }
    SECTION("flex items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a style="display: flex; height: 9px; width: 100px"><div id=b class=s style)html"
        u8R"html(="flex: 0 0 8px">x</div><div id=c class=s style="flex: 0 1 200px; min-width: 0)html"
        u8R"html(">y</div></div><div id=d style="display: flex; flex-direction: column; width: )html"
        u8R"html(9px"><div id=e class=s>x</div></div><div id=f style="display: flex; height: 9p)html"
        u8R"html(x"><div id=g class=s style="width: 8px; max-height: 5px">x</div><div id=h clas)html"
        u8R"html(s=s style="min-height: 12px; width: 5px">x</div></div>)html");
    }
    SECTION("grid containers and items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a class=s style="display: grid; width: 9px; height: 8px"><div id=b>x</div>)html"
        u8R"html(</div><div id=c style="display: grid; grid: 9px 8px / 7px 60px"><div id=d clas)html"
        u8R"html(s=s style="min-width: 0">x</div><div id=e class=s style="min-width: 0; min-hei)html"
        u8R"html(ght: 0">x</div><div id=f class=s style="width: 5px; height: 4px">y</div></div>)html");
    }
    SECTION("ratios and percentages")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a class=s style="aspect-ratio: 1; width: 9px">x</div><div id=b class=s sty)html"
        u8R"html(le="aspect-ratio: 2; height: 6px">x</div><div id=c class=s style="width: 9px; )html"
        u8R"html(height: 9px"><div id=d style="width: 50%; height: 50%">z</div></div><div id=e )html"
        u8R"html(class=s style="aspect-ratio: 1; width: 9px; min-height: 11px">x</div><div id=f)html"
        u8R"html( class=s style="aspect-ratio: 1; width: 90px; max-height: 8px">x</div><div id=)html"
        u8R"html(g class=s style="aspect-ratio: 1; height: 9px; min-width: 12px">x</div>)html");
    }
    SECTION("limits")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a class=s style="aspect-ratio: 1; max-height: 8px">x</div><div id=b class=)html"
        u8R"html(s style="width: 60px; min-height: 12px; max-height: 5px">x</div><div id=c clas)html"
        u8R"html(s=s style="aspect-ratio: 4; width: 40px; padding: 10px">x</div>)html");
    }
    SECTION("on a line")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid; display: inl)html"
        u8R"html(ine-block }</style>text <div id=a class=s style="width: 9px; height: 6px">x</d)html"
        u8R"html(iv> <div id=b class=s style="width: 9px; aspect-ratio: 1">x</div> <div id=c cl)html"
        u8R"html(ass=s style="width: 60px; height: 9px; vertical-align: top">x</div> text)html");
    }
    SECTION("shrunk to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a style="float: left; width: min-content; border: 1px solid"><div id=b cla)html"
        u8R"html(ss=s style="width: 50%">x</div></div><div id=c style="float: left; border: 1px)html"
        u8R"html( solid"><div id=d class=s style="width: 6px">x</div></div><div id=e style="flo)html"
        u8R"html(at: left; width: min-content"><select id=f multiple style="width: 50%"><option)html"
        u8R"html(>One<option selected>Second option<option>3</select></div><div id=g style="flo)html"
        u8R"html(at: left; width: min-content"><select id=h multiple style="width: calc(20px + )html"
        u8R"html(10%)"><option>One<option selected>Second option<option>3</select></div>)html");
    }
    SECTION("table cells")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><tab)html"
        u8R"html(le id=a style="table-layout: fixed; width: 30px; border-spacing: 0"><tr><td id)html"
        u8R"html(=b class=s style="padding: 0; width: 8px">x<td id=c>y</table>)html");
    }
    SECTION("right-to-left")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=b class=s dir=rtl style="width: 8px; height: 30px">x</div><div id=c class=)html"
        u8R"html(s dir=rtl style="width: 8px; height: 6px">x</div>)html");
    }
  }

  TEST_CASE("BlockLayout: scrollbars don't grow the boxes they don't fit in",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    // The render tree makes a column's items at least as high as their scrollbars, though not a row's as
    // wide, starts a vertical box's content outside it, by what its scrollbar doesn't fit by, and gives
    // `both-edges` no room at the start.
    ResolverFixture fixture {AhemDocument(
      u8"body { margin: 0 } .s { overflow: scroll; box-sizing: border-box; border: 1px solid }",
      u8R"html(<div style="display: flex; flex-direction: column; width: 9px; height: 40px"><)html"
      u8R"html(div class=s style="flex: 0 0 7px"></div><div class=s style="flex: 1 0 0; min-h)html"
      u8R"html(eight: 0"></div></div><div class=s style="writing-mode: vertical-rl; width: 8p)html"
      u8R"html(x; height: 7px"></div><div class=s style="scrollbar-gutter: stable both-edges;)html"
      u8R"html( overflow: hidden; width: 20px">x</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children[0].Children[0];
    const auto &column = body.Children[0];
    CHECK(BlockLayoutRectText(column.Children[0].BorderBoxRect) == u8"(0,0) 9x7");
    CHECK(BlockLayoutRectText(column.Children[1].BorderBoxRect) == u8"(0,7) 9x33");
    const auto &vertical = body.Children[1];
    CHECK(BlockLayoutRectText(vertical.BorderBoxRect) == u8"(0,40) 8x7");
    CHECK(BlockLayoutRectText(vertical.ContentBoxRect) == u8"(7,1) 0x0");
    const auto &bothEdges = body.Children[2];
    CHECK(BlockLayoutRectText(bothEdges.BorderBoxRect) == u8"(0,47) 20x12");
    CHECK(BlockLayoutRectText(bothEdges.ContentBoxRect) == u8"(22,1) 0x10");
  }

  TEST_CASE("BlockLayout: ranges match the render tree", "[Layout][BlockLayout][html-ranges]")
  {
    SECTION("ranges")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=range> <input id=b type=range value=0> <input id=)html"
        u8R"html(c type=range value=100> <input id=d type=range min=10 max=20 value=12.3 step=a)html"
        u8R"html(ny> <input id=e type=range value=30 style="width: 77.5px"> <input id=f type=ra)html"
        u8R"html(nge min=5 max=5> text)html");
    }
    SECTION("range displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range style="display: block" value=20><input id=b type)html"
        u8R"html(=range style="display: grid" value=20><input id=c type=range style="display: i)html"
        u8R"html(nline"><input id=d type=range style="float: right"><input id=e type=range styl)html"
        u8R"html(e="position: absolute; right: 10px; top: 200px"><input id=f type=range style=")html"
        u8R"html(display: flex; flex-direction: column; height: 60px; width: 90px">)html");
    }
    SECTION("range sizes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range style="height: 10px"><input id=b type=range styl)html"
        u8R"html(e="height: 50px; border: 2px solid; padding: 3px 7px; margin: 5px 6px 9px"><in)html"
        u8R"html(put id=c type=range style="width: 12px"><input id=d type=range style="width: 1)html"
        u8R"html(00%; max-width: 200px"><input id=e type=range style="min-height: 44px; box-siz)html"
        u8R"html(ing: border-box; padding: 4px"><input id=f type=range style="zoom: 1.5" value=)html"
        u8R"html(25>)html");
    }
    SECTION("ranges shrunk to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div id=a style="float: left; border: 1px solid"><input id=b type=range)html"
        u8R"html(></div><div id=c style="float: left; width: min-content; border: 1px solid"><i)html"
        u8R"html(nput id=d type=range style="width: 50%"></div><div id=e style="float: left; wi)html"
        u8R"html(dth: min-content; border: 1px solid"><input id=f type=range style="width: calc)html"
        u8R"html((20px + 10%)"></div><div id=i style="float: left"><input id=j type=range style="contain: inline-size; contain-intrinsic)html"
        u8R"html(-width: 50px"></div>)html");
    }
    SECTION("range directions")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range dir=rtl value=20> <input id=b type=range value=2)html"
        u8R"html(0 style="writing-mode: vertical-lr"> <input id=c type=range value=20 style="wr)html"
        u8R"html(iting-mode: vertical-rl; direction: rtl"> <input id=d type=range value=20 styl)html"
        u8R"html(e="writing-mode: sideways-lr"> <input id=e type=range value=20 style="writing-)html"
        u8R"html(mode: vertical-lr; width: 40px; height: 90px">)html");
    }
    SECTION("range ticks")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><datalist id=ticks><option value=0><option value=30><option value=100><)html"
        u8R"html(/datalist><input id=a type=range list=ticks> <input id=b type=range list=ticks)html"
        u8R"html( style="height: 14px"> <input id=c type=range list=ticks style="zoom: 2; paddi)html"
        u8R"html(ng: 3px"> <input id=d type=range list=ticks style="appearance: none"> <input i)html"
        u8R"html(d=e type=range list=ticks style="writing-mode: vertical-lr"> <input id=f type=)html"
        u8R"html(range list=ticks style="max-height: 25px"> <input id=g type=range list=none>)html");
    }
    SECTION("ranges without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=range style="appearance: none" value=40> <input id=b t)html"
        u8R"html(ype=range style="appearance: none; height: 50px; width: 90px" list=ticks value)html"
        u8R"html(=40><datalist id=ticks><option value=0><option value=30><option value=100></da)html"
        u8R"html(talist>)html");
    }
    SECTION("range baselines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=range style="contain: layout; margin-bottom: 9px")html"
        u8R"html(> text)html");
    }
    SECTION("range items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div id=a style="display: flex; height: 50px; width: 300px"><input id=b)html"
        u8R"html( type=range value=10><input id=c type=range style="flex: 1" value=10><span>tex)html"
        u8R"html(t</span></div><div id=d style="display: flex; align-items: baseline"><input id)html"
        u8R"html(=e type=range><span>text</span></div><div id=f style="display: grid; width: 20)html"
        u8R"html(0px"><input id=g type=range value=60></div><table><tr><td id=h style="vertical)html"
        u8R"html(-align: baseline; font-size: 40px; line-height: 50px">x<td id=i style="vertica)html"
        u8R"html(l-align: baseline"><input id=j type=range></table>)html");
    }
  }

  TEST_CASE("BlockLayout: progress bars match the render tree", "[Layout][BlockLayout][html-progress-bars]")
  {
    SECTION("progress bars")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <progress id=a value=1 max=4></progress> <progress id=b></progress)html"
        u8R"html(> <progress id=c value=0.5 style="height: 40px; width: 70px"></progress> <prog)html"
        u8R"html(ress id=d value=0 style="border: 5px solid; padding: 3px; margin: 4px"></progr)html"
        u8R"html(ess> text)html");
    }
    SECTION("progress bar displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><progress id=a style="display: block"></progress><progress id=b style=")html"
        u8R"html(display: flex"></progress><progress id=c style="display: inline"></progress><p)html"
        u8R"html(rogress id=d style="float: left"></progress><progress id=e style="position: ab)html"
        u8R"html(solute; top: 100px; bottom: 100px; left: 4px"></progress><progress id=f style=)html"
        u8R"html("display: none"></progress><progress id=g style="min-height: 30px; zoom: 2"></)html"
        u8R"html(progress><progress id=h style="overflow: hidden"></progress>)html");
    }
    SECTION("progress bars without an appearance")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><progress id=a value=1 max=4 style="appearance: none"></progress> <prog)html"
        u8R"html(ress id=b style="appearance: none; height: 30px; border: 1px solid; padding: 2)html"
        u8R"html(px"></progress> <progress id=c value=1 style="appearance: none; display: block)html"
        u8R"html("></progress><progress id=d dir=rtl value=0.3 style="appearance: none"></progr)html"
        u8R"html(ess>)html");
    }
    SECTION("bordered progress bars")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <progress id=a style="appearance: auto; border: 5px solid; padding)html"
        u8R"html(: 3px; margin: 4px"></progress> <progress id=b style="appearance: auto; border)html"
        u8R"html(: 1px solid; width: 60px"></progress> <progress id=c style="appearance: auto; )html"
        u8R"html(border: 1px solid; box-sizing: content-box"></progress><div style="display: fl)html"
        u8R"html(ex; height: 40px"><progress id=d style="appearance: auto; border: 4px solid"><)html"
        u8R"html(/progress></div>)html");
    }
    SECTION("progress bar items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div id=a style="display: flex; height: 50px; width: 300px"><progress i)html"
        u8R"html(d=b></progress><progress id=c style="flex: 1; align-self: center"></progress><)html"
        u8R"html(/div><div id=d style="display: flex; flex-direction: column; height: 60px"><pr)html"
        u8R"html(ogress id=e style="flex: 1"></progress><progress id=f></progress></div><div id)html"
        u8R"html(=g style="display: grid; grid: 30px / 90px"><progress id=h style="width: auto")html"
        u8R"html(></progress></div><div id=i style="float: left; width: min-content"><progress )html"
        u8R"html(id=j style="width: 50%"></progress></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a themed progress bar is a block with no boxes in it",
            "[Layout][BlockLayout][html-progress-bars]")
  {
    ResolverFixture fixture {u8"<progress id=bar style='display: inline'></progress>"};
    (void)fixture.Document->UpdateLayout();
    // Its parts can have styles without showing.
    const auto *inner = DynamicDowncast<Element>(*fixture.ById(u8"bar").UserAgentShadowRoot()->FirstChild());
    REQUIRE(inner);
    (void)const_cast<Element *>(inner)->ComputedStyle({});
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children[0].Children[0];
    REQUIRE(body.Children.size() == 1);
    const auto &bar = Downcast<ElementBox>(*body.Children[0].GeneratingBox);
    CHECK(bar.IsInlineBlockBox());
    CHECK_FALSE(bar.HasChild());
  }

  TEST_CASE("BlockLayout: a progress bar's scrollbars don't move it",
            "[Layout][BlockLayout][html-progress-bars]")
  {
    // The render tree puts one that always has scrollbars, which don't fit in the bar, below the line.
    ResolverFixture fixture {AhemDocument(u8"body { margin: 0 } progress { vertical-align: baseline }",
                                          u8"x<progress style='overflow: scroll'></progress>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children[0].Children[0];
    CHECK(BlockLayoutRectText(body.Children[0].BorderBoxRect) == u8"(10,2) 100x6");
  }

  TEST_CASE("BlockLayout: meters match the render tree", "[Layout][BlockLayout][html-meters]")
  {
    SECTION("meters")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <meter id=a value=0.6></meter> <meter id=b min=1 max=5 value=2 low)html"
        u8R"html(=3 high=4 optimum=5></meter> <meter id=c value=0 style="width: 70.5px; height:)html"
        u8R"html( 21px; border: 2px solid; padding: 3px"></meter> <meter id=d dir=rtl value=0.2)html"
        u8R"html(5></meter> <meter id=e value=1 style="appearance: none"></meter> text)html");
    }
    SECTION("meter displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><meter id=a value=0.6 style="display: block"></meter><meter id=b value=)html"
        u8R"html(0.6 style="display: flex"></meter><meter id=c value=0.6 style="display: inline)html"
        u8R"html("></meter><meter id=d value=0.6 style="float: left; height: auto; width: auto")html"
        u8R"html(></meter><div style="display: flex; height: 40px"><meter id=e value=0.6 style=)html"
        u8R"html("height: auto"></meter></div><meter id=f value=0.6 style="overflow: hidden"></)html"
        u8R"html(meter>)html");
    }
  }

  TEST_CASE("BlockLayout: inline-blocks with layout containment have no baseline",
            "[Layout][BlockLayout][css-contain-2]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(span { display: inline-block; margin: 3px }</style>x <span id=a style="contain)html"
      u8R"html(: layout">in<br>side</span> x <span id=b><div style="contain: layout">in</div>)html"
      u8R"html(</span> x <span id=c><div>one</div><div style="contain: layout">two</div></spa)html"
      u8R"html(n> x<br>x <input id=d style="contain: layout"> x <textarea id=e style="contain)html"
      u8R"html(: layout"></textarea> x <span id=f style="contain: layout"><input type=button )html"
      u8R"html(value=B></span> x)html");
  }

  TEST_CASE("BlockLayout: file inputs match the render tree", "[Layout][BlockLayout][html-file-inputs]")
  {
    SECTION("file inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=file> text<br><input id=b type=file multiple styl)html"
        u8R"html(e="width: 200px; border: 2px solid; padding: 3px 7.5px"> <input id=c type=file)html"
        u8R"html( dir=rtl disabled>)html");
    }
    SECTION("file input buttons")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(#a::file-selector-button { margin: 3px 20px 5px 7px } #b::file-selector-button)html"
        u8R"html( { display: none } #c::file-selector-button { width: 330.4px; margin-right: 10)html"
        u8R"html(% } #d::file-selector-button { display: block; height: 40px } #e::file-selecto)html"
        u8R"html(r-button { float: right } #f::file-selector-button { font-size: 30px; padding:)html"
        u8R"html( 9px }</style>x <input id=a type=file> x<br>x <input id=b type=file> x<br>x <i)html"
        u8R"html(nput id=c type=file> x<br>x <input id=d type=file> x<br>x <input id=e type=fil)html"
        u8R"html(e> x<br>x <input id=f type=file> x)html");
    }
    SECTION("file input displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=file style="display: block"><input id=b type=file styl)html"
        u8R"html(e="display: flex"><input id=c type=file style="display: grid; height: 40px"><i)html"
        u8R"html(nput id=d type=file style="display: inline"><input id=e type=file style="float)html"
        u8R"html(: left"><input id=f type=file style="position: absolute; top: 200px">)html");
    }
    SECTION("file input sizes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="width: 100px"><input id=a type=file style="width: 50%"></di)html"
        u8R"html(v><div style="float: left"><input id=b type=file style="width: 50%"></div><div)html"
        u8R"html( style="float: left"><input id=c type=file style="width: calc(50% + 40px)"></d)html"
        u8R"html(iv><input id=d type=file style="min-width: 400px; max-height: 10px"> x <input id=g type=file style="overflow: hidden; text-indent: 30px; zo)html"
        u8R"html(om: 1.5; font-size: 30px">)html");
    }
    SECTION("file input minimum widths")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(#a::file-selector-button { margin: 0 150px 0 9.5px }</style><div style="displa)html"
        u8R"html(y: inline-block"><input id=a type=file></div><div style="width: min-content"><)html"
        u8R"html(input id=b type=file style="width: 50%"></div><div style="width: min-content; )html"
        u8R"html(border: 1px solid">x<input id=c type=file style="width: calc(20% + 40px)"></di)html"
        u8R"html(v>)html");
    }
    SECTION("file input baselines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(input { padding: 5px }</style>x <input id=a type=file style="overflow: hidden")html"
        u8R"html(> x<br>x <input id=b type=file style="height: 6px"> x<br>x <input id=c type=fi)html"
        u8R"html(le style="contain: layout"> x)html");
    }
    SECTION("file input items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="display: flex; width: 200px; height: 50px"><input id=a type)html"
        u8R"html(=file><input id=b type=file style="align-self: center"></div><div style="displ)html"
        u8R"html(ay: grid; grid-template-columns: auto auto"><input id=c type=file><input id=d )html"
        u8R"html(type=file style="width: 100%"></div>)html");
    }
  }

  TEST_CASE("BlockLayout: colour inputs match the render tree", "[Layout][BlockLayout][html-colour-inputs]")
  {
    SECTION("colour inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <input id=a type=color> text <input id=b type=color value="#ff8000)html"
        u8R"html(" style="width: 80.5px; height: 40px; padding: 3px; border: 3px solid"> text <)html"
        u8R"html(input id=c type=color style="appearance: none"> text <input id=d type=color di)html"
        u8R"html(r=rtl disabled>)html");
    }
    SECTION("colour input displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=color style="display: block"><input id=b type=color st)html"
        u8R"html(yle="display: flex"><input id=c type=color style="display: grid"><input id=d t)html"
        u8R"html(ype=color style="display: inline"><input id=e type=color style="float: left; w)html"
        u8R"html(idth: auto; height: auto"><div style="display: flex; height: 60px"><input id=f)html"
        u8R"html( type=color style="height: auto"></div><input id=g type=color style="contain: )html"
        u8R"html(layout; margin-bottom: 7px">x<input id=h type=color style="overflow: hidden">)html");
    }
  }

  TEST_CASE("BlockLayout: date and time inputs match the render tree",
            "[Layout][BlockLayout][html-date-inputs]")
  {
    SECTION("date and time inputs")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>x <input id=a type=date> x <input id=b type=date value=2026-12-22> x <i)html"
        u8R"html(nput id=c type=time value=13:45:06.789 step=0.001> x<br>x <input id=d type=dat)html"
        u8R"html(etime-local value=2026-12-22T09:30> x<br>x <input id=e type=month value=2026-1)html"
        u8R"html(2> x <input id=f type=week value=2026-W52> x)html");
    }
    SECTION("date input styles")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>x <input id=a type=date style="width: 200.5px; height: 50px; padding: 3)html"
        u8R"html(px; border: 4px solid"> x <input id=b type=date dir=rtl disabled> x<br><input )html"
        u8R"html(id=c type=time style="width: 40px"> x <input id=d type=date style="appearance:)html"
        u8R"html( none; font-size: 30px"> x <input id=e type=date style="contain: layout"> x)html");
    }
    SECTION("date input displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><input id=a type=date style="display: block"><input id=b type=date styl)html"
        u8R"html(e="display: flex"><input id=c type=date style="display: grid"><input id=d type)html"
        u8R"html(=date style="display: inline"><input id=e type=date style="float: left"><div s)html"
        u8R"html(tyle="display: flex; height: 60px"><input id=f type=date></div><div style="wid)html"
        u8R"html(th: 100px"><input id=g type=date style="width: 50%"></div>)html");
    }
  }

  TEST_CASE("BlockLayout: a slider is centred on a vertical line", "[Layout][BlockLayout][html-ranges]")
  {
    // Vertical lines align the centres of their boxes; the render tree stands a slider on its bottom edge
    // there, as on a horizontal line, which makes the line wider.
    for (auto style : {u8"", u8"writing-mode: vertical-lr"})
    {
      ResolverFixture fixture {AhemDocument(
        u8"body { margin: 0 } div { writing-mode: vertical-rl; height: 300px } input { margin: 0 }",
        utf8_string(u8"<div>x<input type=range style='") + style + u8"'></div>")};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      const auto &div = fragments.Children[0].Children[0].Children[0];
      CHECK(div.BorderBoxRect.Width() == 20_lu);
      CHECK(BlockLayoutRectText(div.Children[0].BorderBoxRect) == u8"(0,10) 20x129");
    }
  }

  TEST_CASE("BlockLayout: a sideways line fits a button's borders and padding",
            "[Layout][BlockLayout][css-writing-modes-4][html-buttons]")
  {
    // The render tree makes the vertical box as wide along its line as the button's borders and padding.
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><span id=a style="writing-mode: vertical-rl"><button id=b>V</button></span>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *line = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"a"));
    const auto *button = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"b"));
    REQUIRE(line);
    REQUIRE(button);
    CHECK(button->BorderBoxRect.Height() > 9_lu);
    CHECK(line->BorderBoxRect.Height() == button->BorderBoxRect.Height());
  }

  TEST_CASE("BlockLayout: a field sized by its content fits its placeholder inside its padding",
            "[Layout][BlockLayout][html-text-fields]")
  {
    // The render tree makes it only as high as the placeholder, with its own borders and padding in that
    // (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(::placeholder { font-size: 30px; line-height: 50px } #a, #b { field-sizing: content; )html"
      u8R"html(padding: 7px; border: 1px solid }</style><textarea id=a placeholder="tall"></textarea>)html"
      u8R"html(<input id=b placeholder="tall">)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    // The user agent style sheet gives an `input`'s placeholder a normal line height, 34px.
    for (auto [id, height] : {Pair {u8"a", 66.f}, Pair {u8"b", 50.f}})
    {
      const auto *field = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(id));
      REQUIRE(field);
      INFO("#" << Catch::Detail::stringify(utf8_string(id)));
      CHECK(field->BorderBoxRect.Height().ToFloat() == height);
      CHECK_FALSE(field->HasVerticalScrollbar);
    }
  }

  TEST_CASE("BlockLayout: a block-level text field's text adds no scrollable overflow",
            "[Layout][BlockLayout][html-text-fields]")
  {
    // A text field clips its text. The render tree clears its overflow only on a line, and as a block keeps
    // what it was before its text was centred (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" }</style>)html"
      u8R"html(<div id=a style="overflow: auto; height: 26px"><input value="x" style="display: block; )html"
      u8R"html(height: 3px; margin-top: 18px; padding: 1px; border: 1px solid"></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *scroller = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"a"));
    REQUIRE(scroller);
    CHECK_FALSE(scroller->HasVerticalScrollbar);
    CHECK(scroller->ScrollableOverflow.Height() == LayoutUnit(26));
  }

  TEST_CASE("BlockLayout: a skipped box takes its last remembered size",
            "[Layout][BlockLayout][css-contain-2]")
  {
    // While its content is skipped, `contain-intrinsic-size: auto` sizes it as it was last laid out, as
    // the render tree does.
    web::tests::NavigationFixture fixture(
      u8R"html(<style>body { margin: 0 }</style><div id=box )html"
      u8R"html(style="contain-intrinsic-size: auto 300px"><div style="height: 120px">)html"
      u8R"html(</div></div>)html");
    auto &box = fixture.ById(u8"box");
    fixture.Frame->UpdateRendering();
    REQUIRE(box.LastRememberedLogicalHeight() == LayoutUnit(120));
    REQUIRE_FALSE(
      box.SetAttribute(u8"style", u8"contain-intrinsic-size: auto 300px; content-visibility: hidden")
        .HasException());
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x120\n"
             u8"    body at (0,0) size 800x120\n"
             u8"      div#box at (0,0) size 800x120\n");
  }

  TEST_CASE("BlockLayout: content visibility matches the render tree", "[Layout][BlockLayout][css-contain-2]")
  {
    // A box whose content is skipped lays out none of it, sized as its size containment sizes it.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("hidden")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="content-visibility: hidden; border: 2px solid; padding: 3px">Skipped <b>content</b><div style="height: 50px"></div></div><div id=b style="content-visibility: hidden; contain-intrinsic-size: 120px 40px; width: max-content">x</div><div id=c style="content-visibility: hidden; float: left; contain-intrinsic-size: 30px 20px"><p>float</p></div><span id=d style="display: inline-block; content-visibility: hidden; contain-intrinsic-size: 25px 15px; border: 1px solid">i</span> after)html");
    }
    SECTION("hidden positioned")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="content-visibility: hidden; height: 60px; border: 1px solid"><div style="position: absolute; top: 0; width: 20px; height: 20px"></div><div style="position: relative; height: 10px"></div></div><div id=b style="position: relative; content-visibility: hidden; height: 30px"><span style="position: absolute; top: 5px">abs</span></div>)html");
    }
    SECTION("hidden flex and grid")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; content-visibility: hidden; contain-intrinsic-size: auto 30px"><div>item</div></div><div id=b style="display: grid; content-visibility: hidden"><div>item</div></div><table id=c style="content-visibility: hidden"><tr><td>cell</td></tr></table>)html");
    }
    SECTION("visible and auto")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="content-visibility: visible">shown</div><div id=b style="content-visibility: auto; contain-intrinsic-size: auto 30px">near the top, so shown</div>)html");
    }
  }

  TEST_CASE("BlockLayout: shadow trees match the render tree", "[Layout][BlockLayout][css-scoping-1]")
  {
    // A shadow host's boxes are its shadow tree's, with the nodes assigned to its slots in their place, as
    // the render tree builds them from the composed tree.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("shadow tree")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=h><template shadowrootmode=open><style>p { margin: 4px; border: 1px solid } .n { display: block; color: red }</style><p id=x>shadow <slot></slot> end</p><slot name=b class=n></slot><div>after</div></template>light <span id=s>text</span> <span id=n slot=b>named</span></div>)html");
    }
    SECTION("unslotted and fallback")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=h><template shadowrootmode=open><slot name=none>fallback <b>bold</b></slot> | <span>no slot for the light content</span></template><p>hidden light</p></div><div id=e><template shadowrootmode=open></template>never shown</div>)html");
    }
    SECTION("nested shadow trees")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=h><template shadowrootmode=open><div id=i style="border: 2px solid"><template shadowrootmode=open>[<slot></slot>]</template><slot></slot></div></template>deep</div>)html");
    }
    SECTION("details")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<details id=d><summary id=s>Summary</summary><p>Hidden</p></details><details open id=e><summary>Open</summary><p>Shown content</p></details><details id=f open><p>No summary</p></details>)html");
    }
  }

  TEST_CASE("BlockLayout: an inline box in vertical-lr is where its text is in its line",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Its line's over side is its block end, so its block offset in the line is mirrored, as its text's is.
    // (The render tree's bounding box isn't; KNOWN-ISSUES.md.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" })html"
      u8R"html(</style><div style="writing-mode: vertical-lr"><span>前</span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x15.015625\n"
             u8"    body at (0,0) size 800x15.015625\n"
             u8"      div at (0,0) size 20x15.015625\n"
             u8"        line at (0,0) size 20x15.015625\n"
             u8"          span at (2,0) size 17x15.015625\n"
             u8"          \"前\" at (2,0) size 17x15.015625\n");
  }

  TEST_CASE("BlockLayout: a block-level ruby container keeps its content in order",
            "[Layout][BlockLayout][css-ruby-1]")
  {
    // A ruby inside it is a child of its own, and each run of content around one is in an anonymous ruby
    // container, in order. (The render tree puts what comes after it in the first one; KNOWN-ISSUES.md.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" }</style>)html"
      u8R"html(<ruby style="float: left">aaa<rt>x</rt><ruby>bbb<rt>y</rt></ruby>ccc<rt>z</rt></ruby>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x28\n"
             u8"    body at (0,0) size 800x0\n"
             u8"      ruby at (0,0) size 77.390625x28\n"
             u8"        line at (0,0) size 77.390625x28\n"
             u8"          (anonymous) at (0,9) size 26.6875x17\n"
             u8"          (anonymous) at (0,9) size 26.6875x17\n"
             u8"          rt at (0,0) size 26.6875x9\n"
             u8"          \"aaa\" at (0,9) size 26.6875x17\n"
             u8"          ruby at (26.6875,9) size 26.6875x17\n"
             u8"          (anonymous) at (26.6875,9) size 26.6875x17\n"
             u8"          rt at (26.6875,0) size 26.6875x9\n"
             u8"          \"bbb\" at (26.6875,9) size 26.6875x17\n"
             u8"          (anonymous) at (53.390625,9) size 24x17\n"
             u8"          (anonymous) at (53.390625,9) size 24x17\n"
             u8"          rt at (53.390625,0) size 24x9\n"
             u8"          \"ccc\" at (53.390625,9) size 24x17\n"
             u8"        rt at (0,0) size 26.6875x9\n"
             u8"          line at (0,0) size 26.6875x9\n"
             u8"            \"x\" at (11.34375,0) size 4x9\n"
             u8"        rt at (26.6875,0) size 26.6875x9\n"
             u8"          line at (0,0) size 26.6875x9\n"
             u8"            \"y\" at (11.34375,0) size 4x9\n"
             u8"        rt at (53.390625,0) size 24x9\n"
             u8"          line at (0,0) size 24x9\n"
             u8"            \"z\" at (10,0) size 4x9\n");
  }

  TEST_CASE("BlockLayout: ruby matches the render tree", "[Layout][BlockLayout][css-ruby-1]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("simple")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>漢<rt id=t>kan</rt>字<rt id=u>ji</rt></ruby> after</div>)html");
    }
    SECTION("rb")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>before <ruby id=r><rb id=b>base</rb><rt id=t>annotation text</rt></ruby> after</div>)html");
    }
    SECTION("no base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style) + u8R"html(<div id=d>x<ruby id=r><rt id=t>top</rt></ruby>y</div>)html");
    }
    SECTION("wide annotation")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="width: 120px">Some text <ruby id=r>a<rt id=t>a very long annotation</rt></ruby> and more text to wrap over lines</div>)html");
    }
    SECTION("block ruby")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="float: left; background: #eef">base<rt id=t>ann</rt></ruby>after</div>)html");
    }
    SECTION("align")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="ruby-align: start">ab<rt>a long one</rt></ruby> <ruby style="ruby-align: center">ab<rt>a long one</rt></ruby> <ruby style="ruby-align: space-between">wide base text<rt>a b</rt></ruby> <ruby style="ruby-align: space-around">wide base text<rt>a b</rt></ruby></div>)html");
    }
    SECTION("overhang")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>漢字<ruby id=r>字<rt>longer annotation</rt></ruby>漢字 <ruby style="ruby-overhang: none">字<rt>longer annotation</rt></ruby>字</div>)html");
    }
    SECTION("inter-character")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="ruby-position: inter-character">漢<rt>かん</rt>字<rt>じ</rt></ruby> text</div>)html");
    }
    SECTION("vertical")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-rl; height: 200px"><ruby id=r>漢<rt>かん</rt>字<rt>じ</rt></ruby>テキスト<ruby style="ruby-position: under">下<rt>した</rt></ruby></div>)html");
    }
    SECTION("vertical-lr spans")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><span id=p>前</span><ruby id=r>漢<rt>かん</rt></ruby><span id=q>後</span></div>)html");
    }
    SECTION("vertical-lr under")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><span id=p>前</span><ruby id=r style="ruby-position: under">漢<rt>かん</rt></ruby><span id=q>後</span></div>)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="float: left">a <ruby id=r>b<rt id=t>a long annotation</rt></ruby> c</div><div id=e style="display: inline-block; border: 1px solid">x<ruby>wide base<rt>y</rt></ruby></div><div id=f style="width: min-content">a <ruby>b<rt>annotation words</rt></ruby> c</div><div id=g style="width: max-content">a <ruby>b<rt>annotation words</rt></ruby> c</div>)html");
    }
    SECTION("bidi isolation")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>abc עב<ruby id=r>רית<rt>x</rt></ruby> def</div><div id=e dir=rtl>abc <ruby id=s>de<rt>y</rt></ruby>f ghi</div><div id=f>a <ruby id=u>עב<rt>x</rt>רית<rt>y</rt>12<rt>z</rt></ruby> b</div>)html");
    }
    SECTION("vertical latin annotations")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-rl; height: 160px; line-height: 22px">Text <ruby id=r>base<rt id=t>over</rt></ruby> and <ruby id=s style="ruby-position: under">more<rt id=u>under</rt></ruby></div>)html");
    }
    SECTION("vertical-lr plain")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><span id=p>前</span>漢<span id=q>後</span></div>)html");
    }
    SECTION("vertical-lr")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><ruby id=r>漢<rt>かん</rt>字<rt>じ</rt></ruby>テキスト</div>)html");
    }
    SECTION("nested")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><ruby id=s>漢<rt>kan</rt></ruby><rt>outer</rt></ruby> x</div>)html");
    }
    SECTION("wrapping")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="width: 60px">a <ruby id=r>one<rt>1</rt>two<rt>2</rt>three<rt>3</rt>four<rt>4</rt></ruby> b <ruby>longbasetext<rt>x</rt></ruby> c</div>)html");
    }
    SECTION("styled annotation")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>base<rt id=t style="padding: 2px 4px; border: 1px solid; background: yellow; margin: 0 3px">ann</rt></ruby> after</div>)html");
    }
    SECTION("styled base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="padding: 0 5px; border: 2px solid; background: #ccc"><rb id=b style="padding: 0 3px; background: pink">base</rb><rt>ann</rt></ruby> after</div>)html");
    }
    SECTION("multiple bases")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><rb>漢</rb><rb>字</rb><rt>かん</rt><rt>じ</rt></ruby> x</div>)html");
    }
    SECTION("white space")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r> 漢 <rt> kan </rt> 字 <rt>ji</rt> </ruby> after</div>)html");
    }
    SECTION("rp")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>漢<rp>(</rp><rt>kan</rt><rp>)</rp></ruby></div>)html");
    }
    SECTION("line height")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="line-height: 1"><ruby id=r>base<rt style="font-size: 20px">big ann</rt></ruby> text<br>second line <ruby>b<rt>a</rt></ruby></div>)html");
    }
    SECTION("rtl")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d dir=rtl>עברית <ruby id=r>漢<rt>kan</rt>字<rt>ji</rt></ruby> more</div>)html");
    }
    SECTION("justify")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="width: 150px; text-align: justify">some words <ruby id=r>base<rt>ann</rt></ruby> and some more words to wrap a line</div>)html");
    }
    SECTION("inline-block in base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><span id=i style="display: inline-block; width: 30px; height: 25px; background: teal"></span><rt>ann</rt></ruby> after</div>)html");
    }
    SECTION("not a ruby container")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>x<ruby id=r style="display: block">a<rt id=t>b</rt></ruby>y <ruby id=s style="display: contents">c<rt id=u>d</rt></ruby>z</div>)html");
    }
    SECTION("contents")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><span style="display: contents">漢<rt>kan</rt></span>字</ruby></div>)html");
    }
    SECTION("empty")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>a<ruby id=r></ruby>b<ruby><rt></rt></ruby>c<ruby>x<rt></rt></ruby>d</div>)html");
    }
    SECTION("block ruby elements")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="float: left"><rb id=b>漢</rb><rt>kan</rt><ruby id=s>字<rt>ji</rt></ruby></ruby><ruby style="position: absolute; left: 200px">abs<rt>x</rt></ruby>after</div>)html");
    }
    SECTION("float in base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>base<span id=f style="float: left; width: 20px; height: 20px; background: red"></span><rt>ann</rt></ruby> text</div>)html");
    }
    SECTION("annotation font")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="font-size: 30px"><ruby id=r>大<rt>おお</rt></ruby>きい<ruby style="font-size: 12px">小<rt style="font-size: 20px">ちい</rt></ruby></div>)html");
    }
    SECTION("over under")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="ruby-position: under">base<rt id=t>under</rt></ruby> <ruby id=s>top<rt>over</rt></ruby></div>)html");
    }
  }

  TEST_CASE("BlockLayout: lines in multi-column containers' flows match the render tree",
            "[Layout][BlockLayout][css-multicol-1][css-break-3]")
  {
    // Text balanced into columns, its lines pushed past their boundaries.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 }</style>)html"
      u8R"html(<div id=m class=m><p id=a>Text across columns, as many lines as it takes to fill three of them with words.</p><p id=b>And a second paragraph after it.</p></div>)html");
    // Text right in the container, and in blocks with borders.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 2; column-gap: 20px }</style>)html"
      u8R"html(<div id=m class=m>Text right in the container, over enough lines to split into columns.</div>)html"
      u8R"html(<div id=n class=m><div id=a style="border: 3px solid; padding: 2px">Text in a bordered block, over enough lines to split into columns.</div></div>)html");
  }

  TEST_CASE("BlockLayout: fieldsets laid out as in Chrome match the render tree",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The layouts tests/Rendering/RenderFieldset.cpp has Chrome's measurements for.
    struct Case
    {
      const char8_t *Name;
      const char8_t *Style;
      const char8_t *Body;
    };

    auto testCase = GENERATE(values<Case>({
      {u8"no legend", u8"", u8"<div id=c></div>"},
      {u8"basic", u8"", u8"<legend id=l></legend><div id=c></div>"},
      {u8"short legend", u8"legend{height:4px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"thin border", u8"fieldset{border-width:2px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"padding", u8"fieldset{padding:7px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"text-align center", u8"legend{text-align:center}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"text-align right", u8"legend{text-align:right}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-left auto", u8"legend{margin-left:auto}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin auto", u8"legend{margin-inline:auto}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-left 15", u8"legend{margin-left:15px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"align center", u8"", u8"<legend id=l align=center></legend><div id=c></div>"},
      {u8"align right", u8"", u8"<legend id=l align=right></legend><div id=c></div>"},
      {u8"justify-self center", u8"legend{justify-self:center}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"justify-self end", u8"legend{justify-self:end}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"rtl", u8"fieldset{direction:rtl}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"rtl margin-right 15", u8"fieldset{direction:rtl}legend{margin-right:15px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-bottom", u8"legend{margin-bottom:9px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-top", u8"legend{margin-top:9px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"margin-top short", u8"legend{margin-top:3px;height:4px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"height content-box", u8"fieldset{height:100px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"height border-box", u8"fieldset{height:100px;box-sizing:border-box}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"min-height", u8"fieldset{min-height:100px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"floated legend", u8"legend{float:left}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"abspos legend", u8"legend{position:absolute}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"relative legend", u8"legend{position:relative;left:5px;top:5px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"second legend", u8"", u8"<legend id=l></legend><legend id=m></legend><div id=c></div>"},
      {u8"legend not first", u8"", u8"<div id=c></div><legend id=l></legend>"},
      {u8"wide legend", u8"legend{width:400px}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"shrink to legend", u8"fieldset{width:auto;display:inline-block}legend{width:400px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"shrink to content", u8"fieldset{width:auto;display:inline-block}#c{width:80px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"auto width legend", u8"legend{width:auto}",
       u8"<legend id=l><div style='width:70px;height:20px'></div></legend><div id=c></div>"},
      {u8"min-content", u8"fieldset{width:10px}legend{width:auto}",
       u8"<legend id=l><div style='width:70px;height:20px'></div></legend><div id=c></div>"},
      {u8"vertical-rl",
       u8"fieldset{writing-mode:vertical-rl;height:200px;width:auto}#c{height:auto;width:30px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"vertical-lr",
       u8"fieldset{writing-mode:vertical-lr;height:200px;width:auto}#c{height:auto;width:30px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"display flex", u8"fieldset{display:flex}#c{width:40px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"display grid", u8"fieldset{display:grid}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"overflow auto", u8"fieldset{overflow:auto;height:60px;scrollbar-width:none}#c{height:300px}",
       u8"<legend id=l></legend><div id=c></div>"},
      {u8"display inline", u8"fieldset{display:inline}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"hidden legend", u8"legend{display:none}", u8"<legend id=l></legend><div id=c></div>"},
      {u8"nested in div", u8"", u8"<div><legend id=l></legend></div><div id=c></div>"},
    }));
    INFO(reinterpret_cast<const char *>(testCase.Name));
    CheckBlockLayoutMatchesRenderTree(
      u8"<!DOCTYPE html><style>body{margin:0}fieldset{margin:0;padding:0;border:10px solid #000;width:300px;"
      u8"box-sizing:content-box}legend{padding:0;width:50px;height:20px}#c{height:30px}"
      + utf8_string(testCase.Style) + u8"</style><fieldset id=f>" + testCase.Body + u8"</fieldset>");
  }

  TEST_CASE("BlockLayout: fieldsets match the render tree",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    SECTION("fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset id=a>text</fieldset><fieldset id=b><legend id=l>Legend</legen)html"
        u8R"html(d>text</fieldset><fieldset id=c><p>block</p><legend id=m>Legend</legend><p>blo)html"
        u8R"html(ck</p></fieldset><fieldset id=d></fieldset><fieldset id=e><legend>only</legend)html"
        u8R"html(></fieldset><fieldset id=f><legend></legend>text</fieldset>)html");
    }
    SECTION("fieldset legends in rtl")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { direction: rtl; padding: 3px 5px 7px 21px; border-width: 9px 2px 4p)html"
        u8R"html(x 6px }</style><fieldset><legend id=l0 style="">Leg</legend>text</fieldset><fi)html"
        u8R"html(eldset><legend id=l1 style="text-align: center; width: 31px">Leg</legend>text<)html"
        u8R"html(/fieldset><fieldset><legend id=l2 style="text-align: right">Leg</legend>text</)html"
        u8R"html(fieldset><fieldset><legend id=l3 style="margin: 3px 12px 5px 40px">Leg</legend)html"
        u8R"html(>text</fieldset><fieldset><legend id=l4 style="margin-right: auto">Leg</legend)html"
        u8R"html(>text</fieldset><fieldset><legend id=l5 style="margin: 0 auto; width: 31px">Le)html"
        u8R"html(g</legend>text</fieldset><fieldset><legend id=l6 style="text-align: start">Leg)html"
        u8R"html(</legend>text</fieldset><fieldset><legend id=l7 style="text-align: end">Leg</l)html"
        u8R"html(egend>text</fieldset>)html");
    }
    SECTION("fieldset legends across")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { padding: 3px 5px 7px 21px; border-width: 9px 2px 4px 6px }</style><)html"
        u8R"html(fieldset><legend id=l0 style="">Leg</legend>text</fieldset><fieldset><legend i)html"
        u8R"html(d=l1 style="text-align: center; width: 31px">Leg</legend>text</fieldset><field)html"
        u8R"html(set><legend id=l2 style="text-align: left">Leg</legend>text</fieldset><fieldse)html"
        u8R"html(t><legend id=l3 style="text-align: right">Leg</legend>text</fieldset><fieldset)html"
        u8R"html(><legend id=l4 style="margin: 3px 12px 5px 40px">Leg</legend>text</fieldset><f)html"
        u8R"html(ieldset><legend id=l5 style="margin: 0 auto; width: 31px">Leg</legend>text</fi)html"
        u8R"html(eldset><fieldset><legend id=l6 style="text-align: end">Leg</legend>text</field)html"
        u8R"html(set><fieldset><legend id=l7 style="width: 50%; height: 50%">Leg</legend>text</)html"
        u8R"html(fieldset><fieldset><legend id=l8 style="position: relative; left: 7px; top: 3p)html"
        u8R"html(x">Leg</legend>text</fieldset>)html");
    }
    SECTION("fieldset heights")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { border: 6px solid; padding: 5px } legend { height: 27px }</style><f)html"
        u8R"html(ieldset style="height: 60px"><legend id=l>Legend</legend><div style="height: 5)html"
        u8R"html(0%; border: 1px solid">text</div></fieldset><fieldset style="height: 60px; box)html"
        u8R"html(-sizing: border-box"><legend id=l>Legend</legend><div style="height: 50%; bord)html"
        u8R"html(er: 1px solid">text</div></fieldset><fieldset style="height: 0"><legend id=l>L)html"
        u8R"html(egend</legend><div style="height: 50%; border: 1px solid">text</div></fieldset)html"
        u8R"html(><fieldset style="height: 12px; box-sizing: border-box"><legend id=l>Legend</l)html"
        u8R"html(egend><div style="height: 50%; border: 1px solid">text</div></fieldset><fields)html"
        u8R"html(et style="min-height: 70px"><legend id=l>Legend</legend><div style="height: 50)html"
        u8R"html(%; border: 1px solid">text</div></fieldset><fieldset style="max-height: 9px"><)html"
        u8R"html(legend id=l>Legend</legend><div style="height: 50%; border: 1px solid">text</d)html"
        u8R"html(iv></fieldset><fieldset style="height: 4px; max-height: 2px; box-sizing: borde)html"
        u8R"html(r-box"><legend id=l>Legend</legend><div style="height: 50%; border: 1px solid")html"
        u8R"html(>text</div></fieldset><div style="height: 100px"><fieldset style="height: 60%")html"
        u8R"html(><legend style="height: 50%">x</legend>text</fieldset></div>)html");
    }
    SECTION("fieldset borders")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(legend { padding: 0; line-height: 13px }</style><fieldset style="border: 0 sol)html"
        u8R"html(id"><legend id=l>Legend</legend> text</fieldset><fieldset style="border: 1px s)html"
        u8R"html(olid"><legend id=l>Legend</legend> text</fieldset><fieldset style="border: 12p)html"
        u8R"html(x solid"><legend id=l>Legend</legend> text</fieldset><fieldset style="border: )html"
        u8R"html(13px solid"><legend id=l>Legend</legend> text</fieldset><fieldset style="borde)html"
        u8R"html(r: 14px solid"><legend id=l>Legend</legend> text</fieldset><fieldset style="bo)html"
        u8R"html(rder: 20.5px solid"><legend id=l>Legend</legend> text</fieldset><fieldset styl)html"
        u8R"html(e="border-width: 20px"><legend style="margin: 30px 0 9px">x</legend></fieldset)html"
        u8R"html(>)html");
    }
    SECTION("fieldset margins")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(div { background: tan } p { margin: 12px 0 }</style><div><p>before</p><fieldse)html"
        u8R"html(t style="margin: 20px 5px; border: 0; padding: 0"><legend style="padding: 0; m)html"
        u8R"html(argin: 5px 0">L</legend><p>first</p><p>last</p></fieldset><p>after</p></div><d)html"
        u8R"html(iv><fieldset style="margin: 20px 5px; border: 0; padding: 0"><p>collapses?</p>)html"
        u8R"html(</fieldset></div>)html");
    }
    SECTION("fieldset floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.f { float: left; width: 50px; height: 60px; background: tan }</style><div cla)html"
        u8R"html(ss=f></div><fieldset id=a><legend id=l>Legend</legend><div class=f></div>text<)html"
        u8R"html(/fieldset><div style="clear: both"></div><fieldset id=b><legend><div class=f><)html"
        u8R"html(/div>x</legend>text</fieldset><fieldset style="float: right"><legend id=l>Lege)html"
        u8R"html(nd</legend>floated</fieldset><fieldset style="position: absolute; right: 10px;)html"
        u8R"html( bottom: 40px; width: 90px; height: 50px"><legend id=l>Legend</legend>placed</)html"
        u8R"html(fieldset><fieldset style="position: absolute; top: 300px; bottom: 100px"><lege)html"
        u8R"html(nd id=l>Legend</legend>stretched</fieldset>)html");
    }
    SECTION("fieldset displays")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { width: 90px }</style>x <fieldset style="display: inline"><legend id)html"
        u8R"html(=l>Legend</legend><span>text</span></fieldset> y x <fieldset style="display: i)html"
        u8R"html(nline-block"><legend id=l>Legend</legend><span>text</span></fieldset> y x <fie)html"
        u8R"html(ldset style="display: inline-table"><legend id=l>Legend</legend><span>text</sp)html"
        u8R"html(an></fieldset> y x <fieldset style="display: table"><legend id=l>Legend</legen)html"
        u8R"html(d><span>text</span></fieldset> y x <fieldset style="display: table-row"><legen)html"
        u8R"html(d id=l>Legend</legend><span>text</span></fieldset> y x <fieldset style="displa)html"
        u8R"html(y: table-cell"><legend id=l>Legend</legend><span>text</span></fieldset> y x <f)html"
        u8R"html(ieldset style="display: list-item"><legend id=l>Legend</legend><span>text</spa)html"
        u8R"html(n></fieldset> y x <fieldset style="display: flow-root"><legend id=l>Legend</le)html"
        u8R"html(gend><span>text</span></fieldset> y x <fieldset style="display: inline-flex"><)html"
        u8R"html(legend id=l>Legend</legend><span>text</span></fieldset> y x <fieldset style="d)html"
        u8R"html(isplay: inline-grid"><legend id=l>Legend</legend><span>text</span></fieldset> )html"
        u8R"html(y )html");
    }
    SECTION("flex and grid fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { width: 300px; margin: 0 } legend { margin-bottom: 4px } i { width: )html"
        u8R"html(40px; background: tan }</style><fieldset style="display: flex; height: 80px; a)html"
        u8R"html(lign-items: center"><i>a</i><legend id=l>Legend</legend><i>b</i>bare</fieldset)html"
        u8R"html(><fieldset style="display: flex; flex-direction: column"><legend style="order:)html"
        u8R"html( 3">L</legend><i>a</i><i>b</i></fieldset><fieldset style="display: grid; grid-)html"
        u8R"html(template-columns: 1fr 1fr; gap: 5px"><legend id=l>Legend</legend><i>a</i><i>b<)html"
        u8R"html(/i><i>c</i></fieldset><fieldset style="display: grid; height: 90px; align-cont)html"
        u8R"html(ent: end"><i>a</i><legend id=l>Legend</legend></fieldset><div style="float: le)html"
        u8R"html(ft"><fieldset style="display: flex; width: auto"><legend style="width: 200px">)html"
        u8R"html(L</legend><i>a</i></fieldset></div><div style="float: left"><fieldset style="d)html"
        u8R"html(isplay: grid; width: auto"><legend style="width: 200px">L</legend><i>a</i></fi)html"
        u8R"html(eldset></div>)html");
    }
    SECTION("fieldset items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { margin: 3px }</style><div style="display: flex; height: 120px"><fie)html"
        u8R"html(ldset><legend id=l>Legend</legend>stretched</fieldset><fieldset style="flex: 1)html"
        u8R"html(; align-self: start"><legend id=l>Legend</legend>grows</fieldset><fieldset sty)html"
        u8R"html(le="align-self: center; height: 40px"><legend id=l>Legend</legend>fixed</field)html"
        u8R"html(set></div><div style="display: flex; flex-direction: column; height: 200px"><f)html"
        u8R"html(ieldset style="flex: 1"><legend id=l>Legend</legend>grows</fieldset><fieldset>)html"
        u8R"html(<legend id=l>Legend</legend>text</fieldset></div><div style="display: grid; gr)html"
        u8R"html(id-template-columns: auto auto; grid-auto-rows: 80px"><fieldset><legend id=l>L)html"
        u8R"html(egend</legend>text</fieldset><fieldset style="align-self: end"><legend id=l>Le)html"
        u8R"html(gend</legend>text</fieldset></div>)html");
    }
    SECTION("fieldset widths")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="float: left"><fieldset><legend>a wide legend it is</legend>)html"
        u8R"html(x</fieldset></div><div style="float: left"><fieldset><legend style="margin: 0 )html"
        u8R"html(10px 0 30px">a wide legend</legend>x</fieldset></div><div style="width: 20px">)html"
        u8R"html(<fieldset><legend>narrow legend</legend>x</fieldset></div><div style="width: 2)html"
        u8R"html(0px"><fieldset><legend>x</legend>unbreakable</fieldset></div><div style="float)html"
        u8R"html(: left; clear: left"><fieldset style="overflow: scroll"><legend>a wide legend )html"
        u8R"html(it is</legend>x</fieldset></div><fieldset style="width: max-content"><legend s)html"
        u8R"html(tyle="width: 50%">x</legend>text text</fieldset>)html");
    }
    SECTION("scrolling fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { width: 150px; height: 60px; padding: 4px 10px } p { margin: 5px 0 })html"
        u8R"html(</style><fieldset style="overflow: auto"><legend>Legend</legend><p>one</p><p>t)html"
        u8R"html(wo</p><p>three</p></fieldset><fieldset style="overflow: scroll"><legend style=)html"
        u8R"html("text-align: right">Legend</legend><p>one</p></fieldset><fieldset style="overf)html"
        u8R"html(low: hidden; border-width: 20px"><legend style="width: 300px">Legend</legend><)html"
        u8R"html(p>one</p><p>two</p><p>three</p></fieldset><fieldset style="overflow: scroll; d)html"
        u8R"html(irection: rtl"><legend>Legend</legend><p>one</p></fieldset><fieldset style="ov)html"
        u8R"html(erflow: auto; height: 25px; width: 5px"><legend>Legend</legend><p>one</p></fie)html"
        u8R"html(ldset>)html");
    }
    SECTION("fieldsets in other writing modes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { border-width: 5px 7px 9px 11px; padding: 3px 5px 7px 9px; display: )html"
        u8R"html(inline-block; height: 90px }</style><fieldset style="writing-mode: vertical-rl)html"
        u8R"html(; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: start">L)html"
        u8R"html(eg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; )html"
        u8R"html(direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: left">Leg<)html"
        u8R"html(/legend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; dir)html"
        u8R"html(ection: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: center">Leg</)html"
        u8R"html(legend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; dire)html"
        u8R"html(ction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: right">Leg</le)html"
        u8R"html(gend>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; direct)html"
        u8R"html(ion: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: start">Leg</lege)html"
        u8R"html(nd>text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; directio)html"
        u8R"html(n: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: left">Leg</legend>)html"
        u8R"html(text<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; direction: )html"
        u8R"html(rtl"><legend style="margin: 2px 3px 4px 6px; text-align: center">Leg</legend>t)html"
        u8R"html(ext<p>p</p></fieldset><fieldset style="writing-mode: vertical-rl; direction: r)html"
        u8R"html(tl"><legend style="margin: 2px 3px 4px 6px; text-align: right">Leg</legend>tex)html"
        u8R"html(t<p>p</p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr)html"
        u8R"html("><legend style="margin: 2px 3px 4px 6px; text-align: start">Leg</legend>text<)html"
        u8R"html(p>p</p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr">)html"
        u8R"html(<legend style="margin: 2px 3px 4px 6px; text-align: left">Leg</legend>text<p>p)html"
        u8R"html(</p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr"><le)html"
        u8R"html(gend style="margin: 2px 3px 4px 6px; text-align: center">Leg</legend>text<p>p<)html"
        u8R"html(/p></fieldset><fieldset style="writing-mode: vertical-lr; direction: ltr"><leg)html"
        u8R"html(end style="margin: 2px 3px 4px 6px; text-align: right">Leg</legend>text<p>p</p)html"
        u8R"html(></fieldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legen)html"
        u8R"html(d style="margin: 2px 3px 4px 6px; text-align: start">Leg</legend>text<p>p</p><)html"
        u8R"html(/fieldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legend )html"
        u8R"html(style="margin: 2px 3px 4px 6px; text-align: left">Leg</legend>text<p>p</p></fi)html"
        u8R"html(eldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legend sty)html"
        u8R"html(le="margin: 2px 3px 4px 6px; text-align: center">Leg</legend>text<p>p</p></fie)html"
        u8R"html(ldset><fieldset style="writing-mode: vertical-lr; direction: rtl"><legend styl)html"
        u8R"html(e="margin: 2px 3px 4px 6px; text-align: right">Leg</legend>text<p>p</p></field)html"
        u8R"html(set><fieldset style="writing-mode: sideways-lr; direction: ltr"><legend style=)html"
        u8R"html("margin: 2px 3px 4px 6px; text-align: start">Leg</legend><i style="display: bl)html"
        u8R"html(ock; width: 20px; height: 20px"></i></fieldset><fieldset style="writing-mode: )html"
        u8R"html(sideways-lr; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-alig)html"
        u8R"html(n: left">Leg</legend><i style="display: block; width: 20px; height: 20px"></i>)html"
        u8R"html(</fieldset><fieldset style="writing-mode: sideways-lr; direction: ltr"><legend)html"
        u8R"html( style="margin: 2px 3px 4px 6px; text-align: center">Leg</legend><i style="dis)html"
        u8R"html(play: block; width: 20px; height: 20px"></i></fieldset><fieldset style="writin)html"
        u8R"html(g-mode: sideways-lr; direction: ltr"><legend style="margin: 2px 3px 4px 6px; t)html"
        u8R"html(ext-align: right">Leg</legend><i style="display: block; width: 20px; height: 2)html"
        u8R"html(0px"></i></fieldset><fieldset style="writing-mode: sideways-lr; direction: rtl)html"
        u8R"html("><legend style="margin: 2px 3px 4px 6px; text-align: start">Leg</legend><i st)html"
        u8R"html(yle="display: block; width: 20px; height: 20px"></i></fieldset><fieldset style)html"
        u8R"html(="writing-mode: sideways-lr; direction: rtl"><legend style="margin: 2px 3px 4p)html"
        u8R"html(x 6px; text-align: left">Leg</legend><i style="display: block; width: 20px; he)html"
        u8R"html(ight: 20px"></i></fieldset><fieldset style="writing-mode: sideways-lr; directi)html"
        u8R"html(on: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: center">Leg</lege)html"
        u8R"html(nd><i style="display: block; width: 20px; height: 20px"></i></fieldset><fields)html"
        u8R"html(et style="writing-mode: sideways-lr; direction: rtl"><legend style="margin: 2p)html"
        u8R"html(x 3px 4px 6px; text-align: right">Leg</legend><i style="display: block; width:)html"
        u8R"html( 20px; height: 20px"></i></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: start")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: left">)html"
        u8R"html(Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-t)html"
        u8R"html(b; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: center")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: ltr"><legend style="margin: 2px 3px 4px 6px; text-align: right")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: start")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: left">)html"
        u8R"html(Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-t)html"
        u8R"html(b; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: center")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset style="writing-mode: horizontal-)html"
        u8R"html(tb; direction: rtl"><legend style="margin: 2px 3px 4px 6px; text-align: right")html"
        u8R"html(>Leg</legend>text<p>p</p></fieldset><fieldset><legend style="writing-mode: ver)html"
        u8R"html(tical-rl">Leg</legend>text</fieldset><div style="writing-mode: vertical-rl"><f)html"
        u8R"html(ieldset><legend style="writing-mode: horizontal-tb">Leg</legend>text</fieldset)html"
        u8R"html(></div>)html");
    }
    SECTION("fieldset baselines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { display: inline-block; margin: 2px 0 5px; padding: 3px }</style>x <)html"
        u8R"html(fieldset><legend id=l>Legend</legend>text</fieldset> <fieldset><legend id=l>Le)html"
        u8R"html(gend</legend><p>one</p><p>two</p></fieldset> <fieldset><legend id=l>Legend</le)html"
        u8R"html(gend></fieldset> <fieldset>text<br>more</fieldset> <fieldset></fieldset> <fiel)html"
        u8R"html(dset style="overflow: hidden"><legend id=l>Legend</legend>text</fieldset> <fie)html"
        u8R"html(ldset style="contain: layout"><legend id=l>Legend</legend>text</fieldset> <fie)html"
        u8R"html(ldset><p>one</p><legend id=l>Legend</legend></fieldset> y)html");
    }
    SECTION("fieldset containment")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset style="contain: size"><legend id=l>Legend</legend>text</field)html"
        u8R"html(set><fieldset style="contain: inline-size; float: left"><legend id=l>Legend</l)html"
        u8R"html(egend>text</fieldset><fieldset style="content-visibility: hidden"><legend id=l)html"
        u8R"html(>Legend</legend>text</fieldset><fieldset style="contain: size; contain-intrins)html"
        u8R"html(ic-size: 90px 50px; float: left"><legend id=l>Legend</legend>text</fieldset>)html");
    }
    SECTION("fieldset ratios")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { margin: 0; aspect-ratio: 2; border: 4px solid }</style><fieldset st)html"
        u8R"html(yle="width: 200px; box-sizing: border-box"><legend>Legend</legend>text</fields)html"
        u8R"html(et><fieldset style="height: 100px; box-sizing: border-box"><legend>Legend</leg)html"
        u8R"html(end>text</fieldset>)html");
    }
    SECTION("fieldsets placing boxes")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset { position: relative; height: 70px } b { position: absolute; width: 2)html"
        u8R"html(0px; height: 10px }</style><fieldset><legend id=l>Legend</legend><b style="top)html"
        u8R"html(: 0; left: 0"></b><b style="bottom: 0; right: 0"></b><b style="top: 10%; heigh)html"
        u8R"html(t: 100%"></b>text<b></b></fieldset><fieldset><legend>L<b style="top: 1px; left)html"
        u8R"html(: 1px"></b><b></b></legend>text</fieldset><fieldset><legend style="position: r)html"
        u8R"html(elative">L<b style="top: 1px; left: 1px"></b></legend>text</fieldset>)html");
    }
    SECTION("fieldset legends of other kinds")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset><legend style="display: flex">Leg<i>end</i></legend>text</fie)html"
        u8R"html(ldset><fieldset><legend style="display: grid">Leg<i>end</i></legend>text</fiel)html"
        u8R"html(dset><fieldset><legend style="display: inline">Leg<i>end</i></legend>text</fie)html"
        u8R"html(ldset><fieldset><legend style="display: table">Leg<i>end</i></legend>text</fie)html"
        u8R"html(ldset><fieldset><legend style="display: table-cell">Leg<i>end</i></legend>text)html"
        u8R"html(</fieldset><fieldset><legend style="display: list-item; margin-left: 40px">Leg)html"
        u8R"html(<i>end</i></legend>text</fieldset><fieldset><legend style="overflow: hidden; h)html"
        u8R"html(eight: 9px">Leg<i>end</i></legend>text</fieldset><fieldset><legend style="colu)html"
        u8R"html(mns: 2; width: 120px">Leg<i>end</i></legend>text</fieldset><fieldset><legend s)html"
        u8R"html(tyle="display: contents">Leg<i>end</i></legend>text</fieldset><fieldset><legen)html"
        u8R"html(d style="visibility: hidden">Leg<i>end</i></legend>text</fieldset><fieldset><s)html"
        u8R"html(pan style="display: contents"><legend>in contents</legend></span>text</fieldse)html"
        u8R"html(t><fieldset><legend id=l>Legend</legend><legend>second</legend><legend style=")html"
        u8R"html(float: right">third</legend>text</fieldset><fieldset><legend style="float: lef)html"
        u8R"html(t">f</legend><legend style="position: absolute">a</legend><legend id=l>Legend<)html"
        u8R"html(/legend>text</fieldset>)html");
    }
    SECTION("fieldsets in cells")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><table style="height: 200px"><tr><td><fieldset>text</fieldset><td><fieldset><legend>Legend)html"
        u8R"html(</legend>text</fieldset></table>)html");
    }
    SECTION("fieldset first lines")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(fieldset::first-line { font-size: 24px } #b::first-letter { font-size: 30px }<)html"
        u8R"html(/style><fieldset><legend id=l>Legend</legend>text</fieldset><fieldset id=b><le)html"
        u8R"html(gend id=l>Legend</legend>text</fieldset><fieldset style="display: list-item; m)html"
        u8R"html(argin-left: 30px"><legend id=l>Legend</legend>text</fieldset>)html");
    }
  }

  TEST_CASE("BlockLayout: what a legend adds to its fieldset's border counts once",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree counts it twice in these (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { margin: 0; padding: 0; border: 10px solid } legend { width: 50px; )html"
      u8R"html(height: 30px; padding: 0 } table { height: 200px; border-spacing: 0 } td { padding: 0 }</style>)html"
      u8R"html(<fieldset style="width: 200px; aspect-ratio: 2"><legend></legend></fieldset>)html"
      u8R"html(<fieldset style="height: 100px; aspect-ratio: 2"><legend></legend></fieldset>)html"
      u8R"html(<table><tr><td><fieldset style="height: 50%"><legend></legend></fieldset></table>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children.front().Children.front();
    REQUIRE(body.Children.size() == 3);
    CHECK(body.Children[0].BorderBoxRect.Size() == LayoutSize(220_lu, 120_lu));
    CHECK(body.Children[1].BorderBoxRect.Size() == LayoutSize(220_lu, 120_lu));
    auto dump = DumpFragmentTree(fragments, tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.find(u8"fieldset at (0,40) size 70x120") != utf8_string::npos);
  }

  TEST_CASE("BlockLayout: floats too wide to fit beside match the render tree",
            "[Layout][BlockLayout][css-position]")
  {
    SECTION("float avoiders that do not fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: hidden"><div style="float: left; width: 50px; hei)html"
        u8R"html(ght: 50px"></div><div style="width: 20px"><div style="overflow: hidden; border)html"
        u8R"html(: 1px solid">x</div></div></div><div style="overflow: hidden"><div style="floa)html"
        u8R"html(t: left; width: 50px; height: 50px"></div><div style="width: 20px"><div style=)html"
        u8R"html("overflow: hidden">x</div></div></div><div style="overflow: hidden"><div style)html"
        u8R"html(="float: left; width: 50px; height: 50px"></div><div style="width: 70px"><div )html"
        u8R"html(style="overflow: hidden; min-width: 50px">xxxxxx</div></div></div><div style=")html"
        u8R"html(overflow: hidden"><div style="float: left; width: 50px; height: 50px"></div><d)html"
        u8R"html(iv style="width: 80px"><button style="display: block">wide button</button></di)html"
        u8R"html(v></div><div style="overflow: hidden"><div style="float: left; width: 50px; he)html"
        u8R"html(ight: 50px"></div><div style="width: 80px"><div style="display: flow-root; mar)html"
        u8R"html(gin: 0 -10px">x</div></div></div><div style="overflow: hidden"><div style="flo)html"
        u8R"html(at: left; width: 50px; height: 50px"></div><div style="width: 60px; direction:)html"
        u8R"html( rtl"><fieldset>x</fieldset></div></div>)html");
    }
    SECTION("floats in measured anonymous blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="float: left"><p>L</p><div style="float: left; width: 50px; )html"
        u8R"html(height: 50px"></div>text</div><div style="min-width: min-content"><p>L</p><div)html"
        u8R"html( style="float: left; width: 50px; height: 50px"></div>text</div><div style="fl)html"
        u8R"html(oat: left; clear: left"><div>text<div style="float: left; width: 50px; height:)html"
        u8R"html( 50px"></div></div>more<div style="float: left; width: 50px; height: 50px"></d)html"
        u8R"html(iv></div>)html");
    }
  }

  TEST_CASE("BlockLayout: clipping overflow makes no block formatting context and matches the render tree",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    SECTION("floats leaving clipped overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: clip">x<u style="float: left; width: 30px; height)html"
        u8R"html(: 40px"></u></div>beside<div style="overflow: hidden">avoids</div>)html");
    }
    SECTION("margins through clipped overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: clip"><p>one</p></div><div style="overflow: clip;)html"
        u8R"html( border: 1px solid"><p>two</p></div><div style="overflow: hidden"><p>three</p>)html"
        u8R"html(</div>)html");
    }
    SECTION("clipped overflow beside floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><u style="float: left; width: 30px; height: 40px"></u><div style="overf)html"
        u8R"html(low: clip; border: 1px solid">text</div><div style="overflow: clip; width: 50p)html"
        u8R"html(x; float: left"><u style="float: left; width: 30px; height: 40px"></u>f</div><)html"
        u8R"html(span style="display: inline-block; overflow: clip"><u style="float: left; widt)html"
        u8R"html(h: 30px; height: 40px"></u>i</span>)html");
    }
    SECTION("clipped overflow of the body")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><body style="overflow: clip"><p>one</p><u style="float: left; width: 30)html"
        u8R"html(px; height: 40px"></u></body>)html");
    }
  }

  TEST_CASE("BlockLayout: a floated fieldset too short for its scrollbar is contained at its height",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree's formatting context keeps a height the float had before (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { margin: 4px; height: 30px; width: 90px; border: 4px solid; padding:)html"
      u8R"html( 3px }</style><fieldset style="overflow: scroll; float: left"><legend>Legend</)html"
      u8R"html(legend>one</fieldset>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    CHECK(fragments.Children.front().BorderBoxRect.Height() == 60_lu);
  }

  TEST_CASE("BlockLayout: fieldsets with uncommon legends match the render tree",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    SECTION("baselines from clipping fieldsets")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style>text <div style="display: inline-block"><fieldset style="overflow: hidd)html"
        u8R"html(en"><legend>Legend</legend>one<br>two</fieldset></div>)html");
    }
    SECTION("legends taller than columns")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset style="columns: 2; height: 30px"><legend>one<br>two<br>three<)html"
        u8R"html(p style="break-before: column">four</p></legend>one two three four</fieldset><)html"
        u8R"html(fieldset style="columns: 2"><legend><p style="column-span: all">s</p>x</legend)html"
        u8R"html(>one two</fieldset>)html");
    }
    SECTION("legends pulled up by their margin")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><fieldset style="border-width: 6px"><legend style="margin-bottom: -20px)html"
        u8R"html(">Legend</legend>text</fieldset><fieldset style="border-width: 6px"><legend st)html"
        u8R"html(yle="margin-bottom: -4px">Legend</legend>text</fieldset>)html");
    }
  }

  TEST_CASE("BlockLayout: items flex in the height a size contained fieldset has past its legend",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree doesn't flex them in a contained height (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } fi)html"
      u8R"html(eldset, legend { margin: 0; padding: 0; border: 0 }</style><fieldset style="di)html"
      u8R"html(splay: flex; flex-direction: column; contain: size; contain-intrinsic-size: 10)html"
      u8R"html(0px 90px"><legend style="height: 20px"></legend><p style="flex: 1; margin: 0">)html"
      u8R"html(</p></fieldset>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.find(u8"p at (0,20) size 800x70") != utf8_string::npos);
  }

  TEST_CASE("BlockLayout: an inline-block takes its baseline from a scrolling fieldset in it",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree doesn't, if the fieldset has a vertical scrollbar (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } fi)html"
      u8R"html(eldset, legend { margin: 0; padding: 0; border: 0 }</style>x<div style="displa)html"
      u8R"html(y: inline-block"><fieldset style="overflow: scroll">y</fieldset></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.find(u8"\"x\" at (0,1) size") != utf8_string::npos);
  }

  TEST_CASE("BlockLayout: a line below a float starts at its exact bottom",
            "[Layout][BlockLayout][css2:floats]")
  {
    ResolverFixture fixture {AhemDocument(
      u8"",
      u8"<div style=\"float: left; width: 20px; height: 20.5px\"></div><div style=\"width: 10px\">xx</div>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    // The render tree drops the half pixel.
    const auto &body = fragments.Children.front().Children.front();
    REQUIRE_FALSE(body.Children.back().Lines.empty());
    CHECK(body.Children.back().Lines.back().LineBoxRect.Y() == LayoutUnit(20.5f));
  }

  TEST_CASE("BlockLayout: heights that are their content's",
            "[Layout][BlockLayout][css-sizing-3:sizing-values]")
  {
    // As heights, `min-content` and so on act as auto; as minimum and maximum ones, they're the content's
    // height, or a ratio's from the width, percentages in the content staying those of the specified height.
    CheckBlockLayoutScenes(
      u8".a { width: 50px; background: red } .b { height: 20px }",
      {u8R"html(<div class=a style="height: min-content"><div class=b></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div class=a style="height: 50px; max-height: min-content"><div class=b></div></div>)html",
       u8R"html(<div class=a style="height: 50px; max-height: fit-content; padding: 3px; box-sizing: )html"
       u8R"html(border-box"><div class=b></div></div>)html",
       u8R"html(<div class=a style="height: 100px; max-height: fit-content; padding: 3px; border: )html"
       u8R"html(1px solid"><div class=b></div></div>)html",
       u8R"html(<div class=a style="height: 10px; min-height: fit-content; padding: 3px; box-sizing: )html"
       u8R"html(border-box"><div class=b></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 50% }",
      {u8R"html(<div class=a style="height: 60px; max-height: min-content"><div class=b></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 60px }",
      {u8R"html(<div class=a style="height: min-content; aspect-ratio: 2"></div>)html"
       u8R"html(<div class=a style="height: fit-content; aspect-ratio: 2"><div style="height: 50px">)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(fieldset { width: 50px; margin: 0; padding: 0; border: 2px solid } legend { padding: )html"
      u8R"html(0 } .b { height: 20px })html",
      {u8R"html(<fieldset><legend>aa</legend><div class=b></div></fieldset>)html",
       u8R"html(<fieldset style="height: min-content"><legend>aa</legend><div class=b></div>)html"
       u8R"html(</fieldset>)html",
       u8R"html(<fieldset style="height: 100px; max-height: min-content"><legend>aa</legend>)html"
       u8R"html(<div class=b></div></fieldset>)html",
       u8R"html(<fieldset style="height: 100px"><legend>aa</legend><div class=b></div></fieldset>)html"});
    CheckBlockLayoutScenes(
      u8".a { float: left; width: 50px } .b { height: 20px }",
      {u8R"html(<div class=a style="height: 50px; max-height: max-content"><div class=b></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div class=a rect="0 0 50 20" style="height: 10px; min-height: min-content">)html"
       u8R"html(<div class=b></div></div><div rect="0 20 800 0"></div>)html",
       u8R"html(<div class=a rect="0 0 50 20" style="max-height: 5px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div>)html",
       u8R"html(<div rect="0 0 56 26" class=a style="height: 10px; min-height: max-content; padding: )html"
       u8R"html(3px"><div rect="3 3 50 20" class=b></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 50% }",
      {u8R"html(<div class=a rect="0 0 50 35" style="height: 10px; min-height: max-content">)html"
       u8R"html(<div class=b rect="0 0 50 5"></div><div style="height: 30px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px }",
      {u8R"html(<div class=a rect="0 0 50 20" style="height: 5px; min-height: min-content">aaa bbb)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 60px }",
      {u8R"html(<div class=a rect="0 0 60 30" style="height: 5px; min-height: min-content; )html"
       u8R"html(aspect-ratio: 2">a</div><div class=a rect="0 30 60 30" style="height: 80px; )html"
       u8R"html(max-height: min-content; aspect-ratio: 2"><div style="height: 50px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".b { height: 20px }",
      {u8R"html(<fieldset rect="0 0 54 32" style="width: 50px; margin: 0; padding: 0; border: 2px )html"
       u8R"html(solid; height: 5px; min-height: min-content">)html"
       u8R"html(<legend rect="2 0 20 10" style="padding: 0">aa</legend>)html"
       u8R"html(<div class=b rect="2 10 50 20"></div></fieldset>)html"});
    CheckBlockLayoutRects(
      u8R"html(fieldset { width: 50px; margin: 0; padding: 0; border: 2px solid } legend { padding: )html"
      u8R"html(0 } .b { height: 20px })html",
      {u8R"html(<fieldset rect="0 0 54 32" style="height: 5px; min-height: min-content"><legend>aa)html"
       u8R"html(</legend><div class=b></div></fieldset>)html",
       u8R"html(<div style="height: 80px"><fieldset rect="0 0 54 80" style="height: stretch">)html"
       u8R"html(<legend>aa</legend><div class=b></div></fieldset></div>)html"});
    CheckBlockLayoutRects(
      u8".a { display: inline-block; width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px; font: 10px Ahem }",
      {u8R"html(<div rect="0 0 50 20" class=a style="height: 5px; min-height: max-content">aaa bbb)html"
       u8R"html(</div>)html"});
    // A flex or grid container's are what its items come to in an auto height, which it then lays them out
    // in.
    CheckBlockLayoutScenes(
      u8".i { width: 50px; height: 20px }",
      {u8R"html(<div style="display: flex; flex-direction: column; width: 60px; height: 100px; )html"
       u8R"html(max-height: max-content"><div class=i></div><div style="flex: 1"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".i { width: 50px; height: 20px }",
      {u8R"html(<div rect="0 0 800 20" style="display: flex; height: 5px; min-height: min-content">)html"
       u8R"html(<div class=i></div><div rect="50 0 10 20" style="width: 10px"></div></div>)html",
       u8R"html(<div rect="0 0 60 20" style="display: flex; width: 60px; overflow: auto; height: )html"
       u8R"html(5px; min-height: min-content"><div class=i></div></div>)html"});
    CheckBlockLayoutRects(
      u8".i { width: 50px }",
      {u8R"html(<div rect="0 0 60 30" style="display: grid; width: 60px; grid-template-rows: 30px; )html"
       u8R"html(height: 0; min-height: max-content"><div class=i rect="0 0 50 30"></div></div>)html"
       u8R"html(<div rect="0 30 60 30" style="display: grid; width: 60px; grid-template-rows: 30px; )html"
       u8R"html(height: 50px; max-height: max-content"><div class=i rect="0 30 50 30"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 50 20" class=a style="display: flex; height: 10px; min-height: )html"
       u8R"html(max-content"><div rect="0 0 0 20" class=b></div></div>)html",
       u8R"html(<div rect="0 0 50 20" class=a style="display: grid; height: 10px; min-height: )html"
       u8R"html(max-content"><div rect="0 0 50 20" class=b></div></div>)html"});
    // A table's aren't, as it's never lower than its rows.
    CheckBlockLayoutScenes(
      u8"td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<table style="height: min-content"><tr><td><div style="width: 10px; height: 20px">)html"
       u8R"html(</div></table>)html",
       u8R"html(<table style="height: 10px; min-height: max-content"><tr><td>)html"
       u8R"html(<div style="width: 10px; height: 20px"></div></table>)html"});
  }

  TEST_CASE("BlockLayout: heights that fill their container",
            "[Layout][BlockLayout][css-sizing-4:sizing-values]")
  {
    // `stretch` fills the containing block if that has a definite height, less the box's margins, but for
    // those that collapse with the containing block's; otherwise it's auto, or no limit.
    CheckBlockLayoutScenes(
      u8".a { width: 50px; border: 60px solid }",
      {u8R"html(<div style="height: 100px"><div class=a style="height: stretch"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".c { height: 100px } .a { width: 50px } .b { height: 20px }",
      {u8R"html(<div class=c><div class=a rect="0 0 50 100" style="height: stretch"><div class=b>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 5 58 100" style="height: stretch; margin: 5px 0 )html"
       u8R"html(10px; padding: 3px; border: 1px solid"><div class=b></div></div></div>)html",
       u8R"html(<div class=c style="border-top: 1px solid">)html"
       u8R"html(<div class=a rect="0 6 50 95" style="height: stretch; margin: 5px 0 10px">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c style="padding-bottom: 1px"><div class=a rect="0 5 50 90" )html"
       u8R"html(style="height: stretch; margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c style="display: flow-root"><div class=a rect="0 5 50 85" style="height: )html"
       u8R"html(stretch; margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 5 50 85" style="float: left; height: stretch; )html"
       u8R"html(margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 5 50 85" style="display: inline-block; height: )html"
       u8R"html(stretch; margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 0 50 100" style="min-height: stretch">)html"
       u8R"html(<div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a rect="0 100 50 100" style="height: 150px; max-height: stretch">)html"
       u8R"html(<div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(u8".c { height: 100px } .a { width: 50px } .b { height: 50% }",
                          {u8R"html(<div class=c><div class=a rect="0 0 50 100" style="height: stretch">)html"
                           u8R"html(<div class=b rect="0 0 50 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div><div class=a rect="0 0 50 20" style="height: stretch"><div class=b></div></div>)html"
       u8R"html(</div><div><div class=a rect="0 20 50 5" style="height: 5px; min-height: stretch">)html"
       u8R"html(<div class=b></div></div></div><div><div class=a rect="0 25 50 30" style="height: )html"
       u8R"html(30px; max-height: stretch"><div class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<div rect="0 0 50 100" class=a style="display: flex; height: stretch">)html"
       u8R"html(<div rect="0 0 0 20" class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".c { height: 100px } .a { width: 50px }",
      {u8R"html(<div class=c>text<div class=a rect="0 10 50 100" style="height: stretch"></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8"td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<table rect="0 0 10 100" style="height: stretch"><tr><td rect="0 0 10 100">)html"
       u8R"html(<div rect="0 40 10 20" style="width: 10px; height: 20px"></div></table></div>)html"});
    // In a perpendicular writing mode, a width or height in either axis fills it.
    CheckBlockLayoutRects(
      u8".c { width: 100px; height: 80px } .v { writing-mode: vertical-rl }",
      {u8R"html(<div class=c style="border-top: 1px solid">)html"
       u8R"html(<div class=v rect="7 6 87 75" style="width: stretch; height: stretch; margin: 5px )html"
       u8R"html(6px 10px 7px"></div></div>)html",
       u8R"html(<div class="c v" style="border-right: 1px solid">)html"
       u8R"html(<div rect="7 5 87 65" style="width: stretch; margin: 5px 6px 10px 7px"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: margins below content of another height",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio-margin-collapse]")
  {
    // The last children's bottom margins collapse with the box's if its height is its content's, and are
    // dropped if anything else makes it another one, or a ratio gives it one.
    CheckBlockLayoutRects(
      u8".c { width: 50px } .b { height: 20px; margin-bottom: 10px }",
      {u8R"html(<div class=c style="min-height: 40px"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 40 50 10">a</div><div class=c style="max-height: 10px">)html"
       u8R"html(<div class=b></div></div><div class=c rect="0 60 50 10">a</div>)html"
       u8R"html(<div class=c style="min-height: 20px"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 100 50 10">a</div>)html",
       u8R"html(<div class=c style="height: 50%"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 30 50 10">a</div><div class=c style="height: min-content">)html"
       u8R"html(<div class=b></div></div><div class=c rect="0 70 50 10">a</div>)html"
       u8R"html(<div class=c style="height: stretch"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 110 50 10">a</div><div class=c style="height: 20px">)html"
       u8R"html(<div class=b></div></div><div class=c rect="0 140 50 10">a</div>)html",
       u8R"html(<div class=c style="aspect-ratio: 5 / 2"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 20 50 10">a</div><div rect="0 30 50 20" class=c style="height: )html"
       u8R"html(0; min-height: min-content"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 50 50 10">a</div>)html"});
  }

  TEST_CASE("BlockLayout: flex items sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values][css-flexbox-1]")
  {
    // Across a row, `stretch` is of the container if that's definite, and otherwise of the line.
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div style="display: flex; height: 100px"><div class=a style="height: min-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div style="display: flex; height: 100px">)html"
       u8R"html(<div class=a style="height: 90px; max-height: max-content"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; height: 100px">)html"
       u8R"html(<div class=a style="max-height: max-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=f style="height: 100px"><div rect="5 5 10 90" style="height: stretch; )html"
       u8R"html(margin: 5px"><div class=b></div></div><div rect="20 0 10 100" style="align-self: )html"
       u8R"html(center; min-height: stretch"><div class=b></div></div>)html"
       u8R"html(<div rect="30 0 10 100" style="height: 150px; max-height: stretch"><div class=b>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=f rect="0 0 800 60"><div rect="0 0 10 60" style="height: stretch; )html"
       u8R"html(align-self: start"><div class=b></div></div>)html"
       u8R"html(<div rect="10 0 10 60" style="height: 5px; min-height: stretch"><div class=b></div>)html"
       u8R"html(</div><div rect="20 0 10 60" style="height: 60px; max-height: stretch"><div class=b>)html"
       u8R"html(</div></div><div rect="30 0 10 40" style="width: 10px; height: 40px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-wrap: wrap; width: 50px } .b { width: 30px; height: 20px }",
      {u8R"html(<div class=f rect="0 0 50 100" style="height: 100px; align-content: start">)html"
       u8R"html(<div rect="0 0 30 100" style="height: stretch"><div class=b></div></div>)html"
       u8R"html(<div rect="0 100 30 40" style="width: 30px; height: 40px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-wrap: wrap; width: 50px } .b { width: 20px; height: 20px }",
      {u8R"html(<div class=f rect="0 0 50 60"><div rect="0 0 20 40" style="height: stretch">)html"
       u8R"html(<div class=b></div></div><div rect="20 0 20 40" style="width: 20px; height: 40px">)html"
       u8R"html(</div><div rect="0 40 20 20" style="height: stretch"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; height: 100px } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=f><div rect="0 0 10 20" style="max-height: min-content"><div class=b>)html"
       u8R"html(</div></div><div rect="10 0 10 20" style="align-self: start; height: 5px; )html"
       u8R"html(min-height: max-content"><div class=b></div></div>)html"
       u8R"html(<div rect="20 0 10 20" style="height: fit-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; align-items: baseline } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=f rect="0 0 800 42"><div rect="0 32 10 42" style="height: stretch">a)html"
       u8R"html(</div><div rect="10 0 10 40" style="width: 10px; height: 40px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 800 100" style="display: flex; height: 100px">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="display: flex; height: 100px">)html"
       u8R"html(<div rect="5 5 50 90" class=a style="height: stretch; margin: 5px">)html"
       u8R"html(<div rect="5 5 50 20" class=b></div></div></div>)html"});
    // Down a column, it's of the container's height, if it has one.
    CheckBlockLayoutScenes(
      u8".f { display: flex; flex-direction: column; width: 60px } .b { height: 20px }",
      {u8R"html(<div class=f style="height: 100px"><div style="flex: 1; max-height: min-content">)html"
       u8R"html(<div class=b></div></div><div style="flex: 0 1 0px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div><div style="flex: 1"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.f { display: flex; flex-flow: column wrap; height: 50px } .b { width: 20px; height: )html"
      u8R"html(20px })html",
      {u8R"html(<div class=f style="width: 100px; align-content: start"><div style="width: stretch">)html"
       u8R"html(<div class=b></div></div></div><div class=f style="width: min-content; )html"
       u8R"html(align-content: start"><div style="width: stretch"><div class=b></div></div>)html"
       u8R"html(<div style="width: 40px; height: 20px"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".f { display: flex; width: 100px } .b { width: 20px; height: 20px }",
      {u8R"html(<div class=f><div style="flex-basis: content; width: 50px"><div class=b></div></div>)html"
       u8R"html(<div style="flex-basis: stretch; flex-shrink: 0"><div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex: 0 0 min-content; height: 50px"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex-shrink: 0; height: max-content"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex: 1; max-height: min-content"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex: 0 0 10px; min-height: max-content"><div class=b></div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-direction: column; width: 60px } .b { height: 20px }",
      {u8R"html(<div class=f style="height: 100px"><div rect="5 5 50 90" style="flex: none; height: )html"
       u8R"html(stretch; margin: 5px"><div class=b></div></div></div><div class=f>)html"
       u8R"html(<div rect="0 100 60 20" style="height: stretch"><div class=b></div></div></div>)html",
       u8R"html(<div class=f style="height: 100px"><div rect="0 0 60 100" style="flex-basis: )html"
       u8R"html(stretch; flex-shrink: 0"><div class=b></div></div></div>)html"
       u8R"html(<div class=f style="height: 100px"><div rect="0 100 60 20" style="flex-basis: )html"
       u8R"html(content; height: 50px"><div class=b></div></div>)html"
       u8R"html(<div rect="0 120 60 20" style="flex-basis: min-content; height: 50px"><div class=b>)html"
       u8R"html(</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 800 100" style="display: flex; flex-direction: column; height: )html"
       u8R"html(100px"><div rect="0 0 50 100" class=a style="flex: none; height: stretch">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html"});
    // A flex base size leaves out the item's minimum and maximum.
    CheckBlockLayoutScenes(
      u8".x { width: 40px; height: 20px }",
      {u8R"html(<div style="display: flex; width: 100px"><div class=x style="min-width: )html"
       u8R"html(min-content">aaaa a</div><div class=x style="width: 10px; min-width: max-content">aa )html"
       u8R"html(a</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-direction: column; width: 50px; height: 200px }",
      {u8R"html(<div class=f><div rect="0 0 50 100" style="flex: 1 1 auto; min-height: 50px">a</div>)html"
       u8R"html(<div rect="0 100 50 100" style="flex: 1 1 auto">a</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; width: 200px }",
      {u8R"html(<div class=f><div rect="0 0 100 10" style="flex: 1 1 auto; min-width: 50px">a</div>)html"
       u8R"html(<div rect="100 0 100 10" style="flex: 1 1 auto">a</div></div>)html"});
    CheckBlockLayoutRects(
      u8"img { background: red }",
      {u8R"html(<div rect="0 0 800 200" style="display: flex; flex-direction: column; height: )html"
       u8R"html(200px"><div rect="0 0 800 100" style="flex: 1 1 auto; min-height: 50px">x</div>)html"
       u8R"html(<div rect="0 100 800 100" style="flex: 1 1 auto">y</div></div>)html"});
  }

  TEST_CASE("BlockLayout: grid items sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values][css-grid-2]")
  {
    // They're of the item's grid area, or its content.
    CheckBlockLayoutScenes(
      u8R"html(.g { display: grid; width: 80px; grid-template-rows: minmax(0, 1fr) } .b { width: )html"
      u8R"html(10px; height: 20px })html",
      {u8R"html(<div class=g><div style="min-height: max-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div class=a style="height: min-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".g { display: grid; grid-template: 100px / 80px } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=g><div rect="5 5 70 90" style="height: stretch; margin: 5px">)html"
       u8R"html(<div class=b></div></div></div><div class=g>)html"
       u8R"html(<div rect="0 100 80 20" style="max-height: max-content"><div class=b></div></div>)html"
       u8R"html(</div><div class=g><div rect="0 200 80 20" style="min-height: max-content; )html"
       u8R"html(max-height: 5px"><div class=b></div></div></div>)html",
       u8R"html(<div class=g><div rect="0 0 10 100" style="max-width: max-content"><div class=b>)html"
       u8R"html(</div></div></div><div class=g><div rect="0 100 80 100" style="justify-self: start; )html"
       u8R"html(min-width: stretch"><div class=b></div></div></div><div class=g>)html"
       u8R"html(<div rect="0 240 80 20" style="align-self: center; height: 5px; min-height: )html"
       u8R"html(min-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".g { display: grid; width: 80px } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=g rect="0 0 80 30" style="grid-template-rows: minmax(auto, 30px)">)html"
       u8R"html(<div rect="0 0 80 20" style="height: 5px; min-height: min-content"><div class=b>)html"
       u8R"html(</div></div></div><div class=g rect="0 30 80 20">)html"
       u8R"html(<div rect="0 30 80 20" style="height: stretch"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 800 100" style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="max-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div rect="5 5 50 90" class=a style="height: stretch; margin: 5px">)html"
       u8R"html(<div rect="5 5 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 20" style="display: grid">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: tables sized by keywords",
            "[Layout][BlockLayout][css-sizing-3:sizing-values][css-tables-3]")
  {
    // A table's width may be its content's, and it's never narrower than the narrowest that is.
    CheckBlockLayoutScenes(
      u8R"html(.i { display: inline-block; width: 20px; height: 10px } table, .t { border-spacing: )html"
      u8R"html(0 } td { padding: 0 })html",
      {u8R"html(<table style="width: min-content"><tr><td><b class=i></b> <b class=i></b></table>)html"
       u8R"html(<table style="width: max-content"><tr><td><b class=i></b> <b class=i></b></table>)html"
       u8R"html(<table style="width: fit-content"><tr><td><b class=i></b> <b class=i></b></table>)html"});
    CheckBlockLayoutScenes(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      {u8R"html(<div style="width: 100px"><table style="width: min-content"><td>aa bb</table>)html"
       u8R"html(<table style="width: max-content"><td>aa bb cc dd ee</table>)html"
       u8R"html(<table style="width: fit-content"><td>aa bb cc dd ee</table>)html"
       u8R"html(<table style="width: stretch"><td>aa</table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.i { display: inline-block; width: 20px; height: 10px } table, .t { border-spacing: )html"
      u8R"html(0 } td { padding: 0 })html",
      {u8R"html(<table rect="0 0 50 12" style="width: 200px; max-width: max-content"><tr><td>)html"
       u8R"html(<b class=i></b> <b class=i></b></table><table rect="0 12 50 12" style="width: 10px; )html"
       u8R"html(min-width: max-content"><tr><td><b class=i></b> <b class=i></b></table>)html"
       u8R"html(<table rect="0 24 20 24" style="width: 0"><tr><td><b class=i></b> <b class=i></b>)html"
       u8R"html(</table>)html",
       u8R"html(<div style="width: 200px"><table rect="0 0 200 12" style="width: stretch"><tr><td>)html"
       u8R"html(<b class=i></b></table><table rect="0 12 100 12" style="width: 300px; max-width: )html"
       u8R"html(50%"><tr><td><b class=i></b></table></div>)html"});
    CheckBlockLayoutRects(
      u8".i { display: inline-block; width: 20px; height: 10px } .t { display: table }",
      {u8R"html(<div rect="0 0 44 14" style="float: left">)html"
       u8R"html(<div class=t rect="0 0 44 14" style="border: 5px solid; padding: 2px; width: 30px">)html"
       u8R"html(</div></div><div rect="0 0 30 24" style="width: min-content">)html"
       u8R"html(<div class=t rect="0 14 30 10" style="border: 5px solid; box-sizing: border-box; )html"
       u8R"html(width: 30px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      {u8R"html(<div rect="0 0 100 50" style="width: 100px">)html"
       u8R"html(<table rect="0 0 20 20" style="width: 0"><td rect="0 0 20 20">aa bb</table>)html"
       u8R"html(<table rect="0 20 20 20" style="width: 200px; max-width: min-content">)html"
       u8R"html(<td rect="0 20 20 20">aa bb</table><table rect="0 40 50 10" style="min-width: )html"
       u8R"html(max-content; width: 10px"><td rect="0 40 50 10">aa bb</table></div>)html",
       u8R"html(<div rect="0 0 100 10" style="float: left">)html"
       u8R"html(<table rect="0 0 100 10" style="min-width: 100px"><td rect="0 0 100 10">a</table>)html"
       u8R"html(</div><div rect="100 0 30 20" style="float: left">)html"
       u8R"html(<table rect="100 0 30 20" style="max-width: 30px"><td rect="100 0 30 20">a a a a)html"
       u8R"html(</table></div><div rect="130 0 60 20" style="float: left">)html"
       u8R"html(<div rect="130 0 60 20" style="display: table; width: 50px; border: 5px solid">a)html"
       u8R"html(</div></div>)html"});
    // A percentage maximum height of an indefinite height is none, and a table's ratio sizes it as a block's
    // does.
    CheckBlockLayoutRects(
      u8".t { display: table; width: 20px }",
      {u8R"html(<div class=t rect="0 0 20 10" style="height: 10px; max-height: 50%"></div>)html"
       u8R"html(<div class=t rect="0 10 20 10" style="aspect-ratio: 2"></div>)html"
       u8R"html(<div class=t rect="0 20 60 30" style="aspect-ratio: 2; width: auto; height: 30px">)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      {u8R"html(<table rect="0 0 10 100" style="height: 100px; max-height: 50%">)html"
       u8R"html(<td rect="0 0 10 100">a</table><div rect="0 100 800 50" style="height: 50px">)html"
       u8R"html(<table rect="0 100 10 25" style="height: 100px; max-height: 50%">)html"
       u8R"html(<td rect="0 100 10 25">a</table></div>)html"});
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes between insets",
            "[Layout][BlockLayout][css-position-3:abspos-insets][css-position-3:abspos-margins]")
  {
    // Over-constrained, the inset on its containing block's end side gives way, and so does the auto margin
    // there if there's nothing left for them along its inline axis.
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; right: 30px; top: 5px; bottom: 15px; width: 20px; height: 10px })html",
      {u8R"html(<div class=c><div class=a></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-left: auto; margin-top: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-right: auto; margin-bottom: auto"></div></div>)html",
       u8R"html(<div class=c style="writing-mode: vertical-lr"><div class=a></div></div>)html"
       u8R"html(<div class=c style="writing-mode: vertical-rl"><div class=a></div></div>)html"
       u8R"html(<div class=c style="writing-mode: vertical-rl; direction: rtl"><div class=a></div>)html"
       u8R"html(</div><div class=c style="writing-mode: sideways-lr"><div class=a></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px; direction: rtl } .a { position: )html"
      u8R"html(absolute; left: 10px; right: 30px; top: 5px; bottom: 15px; width: 20px; height: 10px )html"
      u8R"html(})html",
      {u8R"html(<div class=c><div class=a></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-left: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-right: auto"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; right: 30px; top: 5px; bottom: 15px; width: 80px; height: 50px; margin: auto })html",
      {u8R"html(<div class=c><div class=a></div></div><div class=c style="direction: rtl">)html"
       u8R"html(<div class=a></div></div><div class=c style="writing-mode: vertical-lr">)html"
       u8R"html(<div class=a></div></div><div class=c style="writing-mode: vertical-rl; direction: )html"
       u8R"html(rtl"><div class=a></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 200px; height: 50px } .a { position: absolute; )html"
      u8R"html(height: 10px })html",
      {u8R"html(<div class=c dir=rtl><div class=a style="left: 10px; right: 10px; width: 50px">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c><div class=a dir=rtl style="left: 10px; right: 10px; width: 50px">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a style="left: 10px; right: 10px; width: 50px"></div></div>)html",
       u8R"html(<div class=c><div class=a style="writing-mode: vertical-rl; left: 10px; right: 10px; )html"
       u8R"html(width: 50px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=a style="writing-mode: vertical-rl; left: 10px; )html"
       u8R"html(right: 10px; width: 50px"></div></div>)html"});
    // A table is as wide as its columns want in the space between, or from its static position.
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .t { display: table; position: )html"
      u8R"html(absolute; height: 20px } .b { width: 20px })html",
      {u8R"html(<div class=c><div class=t style="left: 10px; right: 20px"><div class=b></div></div>)html"
       u8R"html(</div><div class=c><div class=t style="left: 10px; right: 20px; margin: auto; width: )html"
       u8R"html(40px; top: 0; bottom: 0"></div></div><div class=c>)html"
       u8R"html(<div class=t style="left: 0; width: 100%; margin: 0 5px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .t { display: table; position: )html"
      u8R"html(absolute; height: 20px } .i { display: inline-block; width: 60px; height: 10px })html",
      {u8R"html(<div class=c><div class=t rect="0 0 100 24"><b class=i></b> <b class=i></b></div>)html"
       u8R"html(</div><div class=c><div class=t rect="30 60 70 24" style="left: 30px"><b class=i>)html"
       u8R"html(</b> <b class=i></b></div></div><div class=c>)html"
       u8R"html(<div class=t rect="0 120 120 20" style="width: max-content"><b class=i></b> )html"
       u8R"html(<b class=i></b></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 200px; height: 100px } table { border-spacing: 0; )html"
      u8R"html(position: absolute } td { padding: 0 })html",
      {u8R"html(<div rect="0 0 200 100" class=c><table rect="150 0 50 30" style="left: 150px">)html"
       u8R"html(<td rect="150 0 50 30">aa aa aa aa aa</table></div>)html"});
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values][css-position-3:abspos-auto-size]")
  {
    // `stretch` fills the space between its insets, or from its static position to its containing block's
    // end; its content's sizes leave auto margins what's left over.
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; top: 5px } .b { width: 20px; height: 10px })html",
      {u8R"html(<div class=c><div class=a style="right: 0; bottom: 0; height: min-content; margin: )html"
       u8R"html(auto; width: max-content"><div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a style="right: 0; bottom: 0; max-height: min-content"><div class=b>)html"
       u8R"html(</div></div></div><div class=c><div class=a style="height: 2px; min-height: )html"
       u8R"html(max-content; width: 30px; min-width: 50%"><div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 100px } .a { position: absolute } .b )html"
      u8R"html({ height: 20px; width: 30px })html",
      {u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: max-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: fit-content; margin: )html"
       u8R"html(auto"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 0; bottom: 0; height: fit-content; margin: )html"
       u8R"html(auto"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 0; bottom: 0; max-height: fit-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 0; bottom: 90px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 5px; height: 10px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 100px } .a { position: absolute; )html"
      u8R"html(font: 10px Ahem })html",
      {u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: min-content">aaa bbbb)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: fit-content; padding: )html"
       u8R"html(5px">aaaaa bbbbb</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 10px; width: 10px; min-width: )html"
       u8R"html(max-content">aaa bbbb</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 10px; right: 0; max-width: min-content">aaa )html"
       u8R"html(bbbb</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 10px; width: stretch">aaa</div></div>)html",
       u8R"html(<div class=c><div style="height: 10px; margin-left: 20px; position: static">)html"
       u8R"html(<div class=a style="width: stretch; margin: 0 5px">aaa</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; top: 5px } .b { width: 20px; height: 10px })html",
      {u8R"html(<div class=c><div class=a rect="12 7 56 36" style="width: stretch; height: stretch; )html"
       u8R"html(right: 30px; bottom: 15px; margin: 2px"><div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a rect="10 65 90 55" style="width: 200px; max-width: stretch; min-height: )html"
       u8R"html(stretch"><div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a rect="3 123 94 54" style="left: auto; top: auto; margin: 3px; width: )html"
       u8R"html(stretch; height: stretch"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 100px } .a { position: absolute } .b )html"
      u8R"html({ height: 20px; width: 30px })html",
      {u8R"html(<div rect="0 0 100 100" class=c><div rect="5 10 30 85" class=a style="top: 5px; )html"
       u8R"html(height: stretch; margin: 5px"><div rect="5 10 30 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 100 100" class=c><div rect="0 0 100 10" style="height: 10px"></div>)html"
       u8R"html(<div rect="5 15 30 80" class=a style="height: stretch; margin: 5px">)html"
       u8R"html(<div rect="5 15 30 20" class=b></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: replaced boxes sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values]")
  {
    // They're of its natural size, or through its ratio.
    CheckBlockLayoutScenes(
      u8"svg { display: block }",
      {u8R"html(<svg width=40 height=20 style="height: min-content"></svg>)html",
       u8R"html(<svg width=40 height=20 style="height: 10px; min-height: max-content"></svg>)html",
       u8R"html(<div style="width: 100px"><svg width=40 height=20 style="width: stretch; height: )html"
       u8R"html(auto"></svg></div>)html",
       u8R"html(<div style="width: 100px"><svg width=40 height=20 style="width: 10px; min-width: )html"
       u8R"html(max-content; height: auto"></svg></div>)html"});
    CheckBlockLayoutRects(
      u8"svg { display: block }",
      {u8R"html(<svg rect="0 0 100 50" width=40 height=20 style="width: min-content; height: 50px">)html"
       u8R"html(</svg>)html",
       u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<svg rect="0 0 40 100" width=40 height=20 style="height: stretch"></svg></div>)html",
       u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<svg rect="0 0 200 100" viewBox="0 0 40 20" style="height: stretch; width: auto">)html"
       u8R"html(</svg></div>)html"});
  }

  TEST_CASE("BlockLayout: replaced boxes' sizes",
            "[Layout][BlockLayout][css-sizing-3:intrinsic-sizes][CSS2:visudet:inline-replaced-width]")
  {
    // A canvas has a natural size and ratio, which its specified size, its limits and `aspect-ratio` go
    // through.
    CheckBlockLayoutScenes(
      u8"canvas { display: block }",
      {u8R"html(<canvas width=40 height=20></canvas><canvas width=40 height=20 style="width: 100px">)html"
       u8R"html(</canvas><canvas width=40 height=20 style="height: 100px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="width: 10px; height: 100px"></canvas><canvas>)html"
       u8R"html(</canvas>)html",
       u8R"html(<canvas width=40 height=20 style="max-width: 20px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="min-height: 40px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="max-width: 20px; min-height: 40px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="min-width: 60px; max-height: 10px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="min-width: 60px; min-height: 100px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="max-width: 30px; max-height: 5px"></canvas>)html"});
    CheckBlockLayoutScenes(
      u8"canvas { display: block; aspect-ratio: auto }",
      {u8R"html(<canvas width=0 height=20 style="width: 50px"></canvas>)html"
       u8R"html(<canvas width=40 height=0 style="height: 50px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="contain: size"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="contain: size; contain-intrinsic-size: 30px 50px; )html"
       u8R"html(width: 60px"></canvas>)html"});
    CheckBlockLayoutRects(
      u8"canvas { display: block }",
      {u8R"html(<canvas width=40 height=20 rect="0 0 100 100" style="width: 100px; aspect-ratio: 1">)html"
       u8R"html(</canvas><canvas width=40 height=20 rect="0 100 40 40" style="aspect-ratio: 1">)html"
       u8R"html(</canvas><canvas width=40 height=20 rect="0 140 100 50" style="aspect-ratio: auto 1; )html"
       u8R"html(height: 50px"></canvas><canvas width=40 height=20 rect="0 190 60 60" )html"
       u8R"html(style="aspect-ratio: 1; box-sizing: border-box; border: 5px solid; width: 60px">)html"
       u8R"html(</canvas>)html"});
    // Keywords are of its content's size, through its ratio if the other axis has a definite size, or of what
    // it fills.
    CheckBlockLayoutRects(
      u8"canvas { display: block }",
      {u8R"html(<canvas width=40 height=20 rect="0 0 200 100" style="width: min-content; height: )html"
       u8R"html(100px"></canvas><canvas width=40 height=20 rect="0 100 100 50" style="width: 100px; )html"
       u8R"html(height: max-content"></canvas><canvas width=40 height=20 rect="0 150 100 50" )html"
       u8R"html(style="width: 100px; height: 100px; max-height: min-content"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="0 200 200 100" style="width: 10px; height: 100px; )html"
       u8R"html(min-width: max-content"></canvas><canvas width=40 height=20 rect="0 300 40 20" )html"
       u8R"html(style="width: fit-content; height: fit-content"></canvas>)html",
       u8R"html(<div style="width: 100px; height: 80px"><canvas width=40 height=20 rect="0 0 100 50" )html"
       u8R"html(style="width: stretch"></canvas><canvas width=40 height=20 rect="0 50 160 80" )html"
       u8R"html(style="height: stretch"></canvas><canvas width=40 height=20 rect="0 130 100 50" )html"
       u8R"html(style="min-width: stretch"></canvas><canvas width=40 height=20 rect="0 180 100 50" )html"
       u8R"html(style="width: 300px; max-width: stretch"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="0 230 50 40" style="width: 50%; height: 50%">)html"
       u8R"html(</canvas></div>)html"});
    // In flex and grid containers, and absolutely positioned.
    CheckBlockLayoutRects(
      u8"canvas { display: block }",
      {u8R"html(<div style="display: flex; width: 200px; height: 80px">)html"
       u8R"html(<canvas width=40 height=20 rect="0 0 160 80"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="160 0 40 20" style="align-self: start"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="200 0 40 20" style="flex: 1; align-self: start">)html"
       u8R"html(</canvas></div><div style="display: grid; grid: 80px / 100px">)html"
       u8R"html(<canvas width=40 height=20 rect="0 80 40 20"></canvas></div>)html"
       u8R"html(<div style="display: grid; grid: 80px / 100px; place-items: stretch">)html"
       u8R"html(<canvas width=40 height=20 rect="0 160 160 80" style="align-self: stretch; )html"
       u8R"html(justify-self: start"></canvas></div>)html"});
    CheckBlockLayoutRects(
      u8"canvas { position: absolute }",
      {u8R"html(<div style="position: relative; width: 100px; height: 80px">)html"
       u8R"html(<canvas width=40 height=20 rect="10 10 40 20" style="left: 10px; right: 10px; top: )html"
       u8R"html(10px; bottom: 10px"></canvas><canvas width=40 height=20 rect="30 30 40 20" )html"
       u8R"html(style="inset: 0; margin: auto"></canvas><canvas width=40 height=20 rect="10 10 80 )html"
       u8R"html(40" style="inset: 10px; width: stretch"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="10 10 120 60" style="inset: 10px; height: stretch">)html"
       u8R"html(</canvas><canvas width=40 height=20 rect="50 55 50 25" style="right: 0; bottom: 0; )html"
       u8R"html(width: 50%"></canvas></div>)html"});
    // On a line, and shrunk to fit.
    CheckBlockLayoutScenes(
      u8"",
      {u8R"html(<span><canvas width=40 height=20 style="border: 1px solid; padding: 2px; margin: )html"
       u8R"html(3px"></canvas></span>aa<canvas width=40 height=20 style="float: right"></canvas>)html"
       u8R"html(<div style="writing-mode: vertical-rl"><canvas width=40 height=20></canvas></div>)html"});
    CheckBlockLayoutScenes(
      u8"canvas { max-width: 100% }",
      {u8R"html(<div style="float: left"><canvas width=60 height=30></canvas></div>)html"
       u8R"html(<div style="width: 30px; clear: both"><canvas width=60 height=30></canvas></div>)html"
       u8R"html(<div style="width: min-content"><canvas width=60 height=30 style="width: 100%">)html"
       u8R"html(</canvas></div>)html"});
  }

  TEST_CASE("BlockLayout: widths that come from a definite height",
            "[Layout][BlockLayout][css-sizing-3:percentage-sizing]")
  {
    // What shrinks to fit is as wide as its content comes to in its height, if that's definite before layout.
    constexpr auto style = u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }";
    auto scene = [](utf8_stringview container, utf8_stringview content)
    {
      auto cut = container.find(u8'@');
      return utf8_string(container.substr(0, cut)) + utf8_string(content)
             + utf8_string(container.substr(cut + 1));
    };
    constexpr utf8_stringview containers[] = {
      u8R"html(<div id=c style="height: 50px; width: max-content">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e style="height: 80%">@</div></div>)html",
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e style="float: left; height: 50%">@</div></div>)html",
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e style="display: inline-block; height: 50%">@</div></div>)html",
      u8R"html(<div id=c style="float: left; height: 50px; min-height: 60px">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px; max-height: 40px">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px; padding: 5px; box-sizing: border-box">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 48px; column-width: 20px">@</div>)html",
      u8R"html(<div id=c style="height: 50px; width: max-content; writing-mode: vertical-rl">@</div>)html",
      u8R"html(<div style="height: 100px"><div id=c style="height: 50%; width: max-content">@</div></div>)html",
      u8R"html(<div style="display: flex; height: 50px"><div id=c style="height: 50%">@</div></div>)html",
      u8R"html(<div style="display: grid; grid-template: 50px / max-content">@</div>)html",
      u8R"html(<div style="position: relative; height: 80px"><div id=c style="position: absolute; top: 10px; bottom: 20px">@</div></div>)html",
      u8R"html(<div style="position: relative; height: 80px"><div id=c style="position: absolute; height: 50%">@</div></div>)html",
      u8R"html(<div id=c style="height: 50px; display: table-cell">@</div>)html",
      // Heights that aren't.
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e>@</div></div>)html",
      u8R"html(<div id=c style="float: left; min-height: 50px">@</div>)html",
      u8R"html(<div id=c style="float: left; max-height: 50px">@</div>)html",
      u8R"html(<div style="display: flex; height: 50px"><div id=c style="align-self: start">@</div></div>)html",
    };
    constexpr utf8_stringview contents[] = {
      u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%"></svg>)html",
      u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block"></svg>)html",
      u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; max-height: 50%"></svg>)html",
      u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; min-height: 150%"></svg>)html",
      u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div>)html",
    };
    for (auto container : containers)
    {
      for (auto content : contents)
      {
        // Too tall for a column, it's cut in two by the old engine ("ColumnLayout: columns are as high as
        // they need to be").
        if (container.contains(u8"column-width") && content.contains(u8"min-height"))
        {
          continue;
        }
        CheckBlockLayoutScenes(style, {scene(container, content)});
      }
    }
    // The render tree leaves out some that are only definite once a flex or grid container has sized its
    // items.
    CheckBlockLayoutScenes(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><svg id=d viewBox="0 0 200 100" style="width: auto; )html"
       u8R"html(height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><svg id=d viewBox="0 0 200 100" style="width: auto; )html"
       u8R"html(height: 100%; display: block"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><svg id=d viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><div id=d style="height: 100%; aspect-ratio: 2">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap"><div id=c>)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap"><div id=c>)html"
       u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start"><div id=c>)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start"><div id=c>)html"
       u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 100 50" style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" style="width: auto; height: 100%">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 100 100" style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" width=200 height=100 style="width: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 300 100" style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d rect="0 0 300 150" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 30 30" style="height: 30px">)html"
       u8R"html(<svg id=d rect="0 0 30 15" viewBox="0 0 200 100" width=200 height=100 style="width: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap"><div id=c rect="0 0 0 50">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" style="width: auto; height: 100%">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap">)html"
       u8R"html(<div id=c rect="0 0 200 100"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap">)html"
       u8R"html(<div id=c rect="0 0 200 100"><svg id=d rect="0 0 300 150" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 50"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(style="width: auto; height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 100"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 300 100"><svg id=d rect="0 0 300 150" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 50 25" style="height: 50%">)html"
       u8R"html(<svg id=d rect="0 0 50 25" viewBox="0 0 200 100" width=200 height=100 style="width: )html"
       u8R"html(auto; height: 100%"></svg></div></div>)html",
       u8R"html(<table><tr><td id=c rect="0 0 200 100" style="height: 50px">)html"
       u8R"html(<div id=e rect="0 25 200 50" style="height: 50%">)html"
       u8R"html(<svg id=d rect="0 25 100 50" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="width: auto; height: 100%"></svg></div></table>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 100 50">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="display: block; width: auto; height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="5 5 70 40" style="margin: )html"
       u8R"html(5px; padding: 5px"><svg id=d rect="10 10 60 30" viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="display: block; width: auto; height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template-rows: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 50"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="display: block; width: auto; height: 100%"></svg></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 100 50"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="display: block; width: auto; height: 100%"></svg></div>)html"
       u8R"html(</div>)html",
       u8R"html(<table><tr><td id=c rect="0 0 200 100" style="height: 50px">)html"
       u8R"html(<div id=e rect="0 25 200 50" style="height: 50%">)html"
       u8R"html(<svg id=d rect="0 25 100 50" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="display: block; width: auto; height: 100%"></svg></div></table>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 100 50">)html"
       u8R"html(<div id=d rect="0 0 100 50" style="height: 100%; aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="5 5 70 40" style="margin: )html"
       u8R"html(5px; padding: 5px"><div id=d rect="10 10 60 30" style="height: 100%; aspect-ratio: )html"
       u8R"html(2"></div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template-rows: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 50"><div id=d rect="0 0 100 50" style="height: 100%; )html"
       u8R"html(aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 100 50"><div id=d rect="0 0 100 50" style="height: 100%; )html"
       u8R"html(aspect-ratio: 2"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { line-height: 0 } td { padding: 0 }",
      {u8R"html(<div id=c rect="0 0 150 50" style="height: 50px; display: flex; width: max-content">)html"
       u8R"html(<svg id=d rect="0 0 150 75" width=200 height=100 viewBox="0 0 200 100" style="width: )html"
       u8R"html(auto; height: auto; min-height: 150%"></svg></div>)html"});
    // Vertical text wraps in it.
    CheckBlockLayoutScenes(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=d style="writing-mode: vertical-rl; font: 10px Ahem">aa aa aa</div></div>)html",
       u8R"html(<div id=c style="float: left; height: 50px; column-width: 20px">)html"
       u8R"html(<div id=d style="writing-mode: vertical-rl; font: 10px Ahem">aa aa aa</div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div id=c rect="0 0 20 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=d rect="0 0 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div id=c rect="0 0 20 50" style="float: left; height: 50px"><span>)html"
       u8R"html(<div id=d rect="0 0 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></span></div>)html",
       u8R"html(<div id=c rect="0 0 30 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 30 40" style="height: 80%">)html"
       u8R"html(<div id=d rect="0 0 30 40" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 10 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 10 80"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 30 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 30 25" style="float: left; height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 30 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 30 25" style="display: inline-block; height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 10 80" style="float: left; min-height: 50px">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div id=c rect="0 0 10 50" style="float: left; max-height: 50px">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div id=c rect="0 0 20 60" style="float: left; height: 50px; min-height: 60px">)html"
       u8R"html(<div id=d rect="0 0 20 60" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 20 50">)html"
       u8R"html(<div id=d rect="0 0 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 10 80" )html"
       u8R"html(style="align-self: start"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="5 5 40 40" style="margin: )html"
       u8R"html(5px; padding: 5px"><div id=d rect="10 10 30 30" style="writing-mode: vertical-rl; )html"
       u8R"html(font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 30 25" style="height: )html"
       u8R"html(50%"><div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px )html"
       u8R"html(Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap">)html"
       u8R"html(<div id=c rect="0 0 10 80"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; float: left" id=f rect="0 0 20 50">)html"
       u8R"html(<div id=c rect="0 0 20 50"><div id=d rect="0 0 20 50" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 10 80" style="flex: 1">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 30 25" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; float: left" id=f )html"
       u8R"html(rect="0 0 30 50"><div id=c rect="0 0 30 25" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 10 80"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template-rows: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 20 50"><div id=d rect="0 0 20 50" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 20 50"><div id=d rect="0 0 20 50" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 30 25" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 30 30" style="height: 30px">)html"
       u8R"html(<div id=d rect="0 0 30 30" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content; float: left" id=f )html"
       u8R"html(rect="0 0 30 50"><div id=c rect="0 0 30 30" style="height: 30px">)html"
       u8R"html(<div id=d rect="0 0 30 30" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="position: relative; height: 80px">)html"
       u8R"html(<div id=c rect="0 10 20 50" style="position: absolute; top: 10px; bottom: 20px">)html"
       u8R"html(<div id=d rect="0 10 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="position: relative; height: 80px">)html"
       u8R"html(<div id=c rect="0 0 30 40" style="position: absolute; height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 40" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="position: relative; height: 80px">)html"
       u8R"html(<div id=c rect="10 0 30 40" style="position: absolute; height: 50%; left: 10px">)html"
       u8R"html(<span><div id=d rect="10 0 30 40" style="writing-mode: vertical-rl; font: 10px )html"
       u8R"html(Ahem">aa aa aa</div></span></div></div>)html",
       u8R"html(<table><tr><td id=c rect="0 0 10 80" style="height: 50px">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div><td id=e rect="10 0 10 80">x</table>)html",
       u8R"html(<table style="height: 50px"><tr><td id=c rect="0 0 10 80">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div><td id=e rect="10 0 10 80">x</table>)html",
       u8R"html(<table><tr><td id=c rect="0 0 10 80" style="height: 50px">)html"
       u8R"html(<div id=e rect="0 20 10 40" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 20 30 40" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></table>)html"});
  }

  TEST_CASE("BlockLayout: boxes beside floats, right to left",
            "[Layout][BlockLayout][CSS2:visuren:bfc-next-to-float]")
  {
    // Boxes that avoid floats go beside them, from the line's start, or below them, whichever way their
    // container, its block formatting context and they themselves run.
    CheckBlockLayoutScenes(
      u8".f { width: 30px; height: 30px } .c { width: 100px }",
      {u8R"html(<div class=c dir=rtl><div class=f style="float: right"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: 50px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=f style="float: right"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: 50px"></div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root"><div class=f style="float: right">)html"
       u8R"html(</div><div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root"><div class=f style="float: left">)html"
       u8R"html(</div><div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root"><div class=f style="float: left">)html"
       u8R"html(</div>aa bb cc dd ee</div>)html",
       u8R"html(<div class=c style="display: flow-root"><div dir=rtl>)html"
       u8R"html(<div class=f style="float: left"></div>aa bb cc dd ee</div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root">)html"
       u8R"html(<div dir=ltr style="margin: 0 10px 0 20px"><div class=f style="float: left">)html"
       u8R"html(</div>aa bb cc dd ee</div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root">)html"
       u8R"html(<div dir=ltr style="margin: 0 10px 0 20px"><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px"></div></div></div>)html",
       u8R"html(<div class=c style="display: flow-root"><div dir=rtl style="margin: 0 10px 0 20px">)html"
       u8R"html(<div class=f style="float: left"></div><div style="display: flow-root; height: )html"
       u8R"html(20px"></div></div></div>)html"});
    // Auto margins centre one in what the floats leave of the line, a width of its content's too.
    CheckBlockLayoutScenes(
      u8".f { width: 30px; height: 30px } .c { width: 100px }",
      {u8R"html(<div class=c><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: 50px; margin: 0 auto"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; max-width: 50px; margin: 0 auto">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: min-content; margin: 0 auto">aa)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { width: 30px; height: 30px } .c { width: 100px }",
      {u8R"html(<div rect="0 0 100 20" class=c><div rect="0 0 30 30" class=f style="float: left">)html"
       u8R"html(</div><div rect="30 0 70 20" style="display: flow-root; height: 20px; width: )html"
       u8R"html(fit-content; margin: 0 auto">aa aa aa aa</div></div>)html",
       u8R"html(<div rect="0 0 100 20" class=c><div rect="0 0 30 30" class=f style="float: left">)html"
       u8R"html(</div><div rect="30 0 70 20" style="display: flow-root; height: 20px; width: )html"
       u8R"html(fit-content">aa aa aa aa</div></div>)html"});
  }

  TEST_CASE("BlockLayout: floats separated by white space",
            "[Layout][BlockLayout][css-sizing-3:intrinsic-sizes]")
  {
    // In what shrinks to fit, floats sit side by side, with the lines' content between them; at its
    // narrowest, nothing goes beside anything.
    CheckBlockLayoutScenes(
      u8".w { float: left; width: 50px; height: 10px }",
      {u8R"html(<div style="width: 200px"><div id=o style="float: left"><div class=w></div> )html"
       u8R"html(<div class=w></div> <div class=w></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div id=i><div class=w>)html"
       u8R"html(</div> <div class=w></div> <div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div id=i><div class=w>)html"
       u8R"html(</div><div class=w></div><div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div id=i>a<div class=w>)html"
       u8R"html(</div> <div class=w></div> <div class=w></div></div></div></div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w></div><div class=w></div>)html"
       u8R"html(<div class=w></div>a</div>)html",
       u8R"html(<div id=o style="width: max-content">a<div class=w></div><div class=w></div>)html"
       u8R"html(<div class=w></div></div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w style="height: 0"></div> )html"
       u8R"html(<div class=w style="height: 0"></div></div>)html",
       u8R"html(<div id=o style="width: min-content">aa<div class=w></div> bb <div class=w></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div id=o style="width: min-content"><div class=w></div>aa bbbbbbb</div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w></div>aa<br><div class=w>)html"
       u8R"html(</div>bb cc</div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w style="margin-left: -10px">)html"
       u8R"html(</div>aa <div class=w style="margin-right: -5px"></div>bb cc</div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px"><div><div class=w>)html"
       u8R"html(</div> <div class=w></div> <div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px">)html"
       u8R"html(<div style="max-width: fit-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px">)html"
       u8R"html(<div style="max-width: max-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px">)html"
       u8R"html(<div style="max-width: max-content"><div class=w></div><div class=w></div>)html"
       u8R"html(<div class=w></div></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.l { float: left; width: 50px; height: 10px } .r { float: right; width: 30px; )html"
      u8R"html(height: 10px })html",
      {u8R"html(<div style="width: 200px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 60px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 60px"><div id=o style="float: left"><div class=l></div>)html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=r></div> aa bb</div></div>)html",
       u8R"html(<div style="width: 60px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=r></div> aa bb</div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o dir=rtl style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=r></div> aa bb</div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left; padding: 0 5px 0 7px; )html"
       u8R"html(border-left: 3px solid"><div class=l></div> <div class=r></div> aa<br>bb )html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="width: min-content"><div class=l></div> )html"
       u8R"html(<div class=r></div></div><div id=p style="width: max-content"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=l></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".w { float: right; width: 50px; height: 10px }",
      {u8R"html(<div id=o style="width: max-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div>)html"});
    CheckBlockLayoutRects(
      u8".w { float: left; width: 50px; height: 10px }",
      {u8R"html(<div style="width: 200px"><div id=o rect="0 0 150 20" style="float: left"><p></p>)html"
       u8R"html(<div id=i rect="0 10 150 0"><span></span><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: inline boxes' edges, right to left", "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An inline box's margins, borders and padding stay on their own sides, on its first and last lines by
    // its own direction.
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(<div dir=rtl style="width: 200px">aa <span style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb</span> cc</div>)html",
       u8R"html(<div dir=rtl style="width: 200px">aa <span style="padding-right: 20px; border-right: )html"
       u8R"html(3px solid; margin-right: 7px">bb</span> cc</div>)html",
       u8R"html(<div dir=rtl style="width: 60px">aa <span style="padding-right: 20px; border-right: )html"
       u8R"html(3px solid; margin-right: 7px">bb cc dd ee</span> ff</div>)html",
       u8R"html(<div dir=rtl style="width: 60px">aa <span style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb cc dd ee</span> ff</div>)html",
       u8R"html(<div style="width: 60px">aa <span dir=rtl style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb cc dd ee</span> ff</div>)html",
       u8R"html(<div style="width: 200px">aa <span dir=rtl style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb cc</span> ff</div>)html"});
    // So do an atomic inline-level box's, and a float's.
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } i { display: inline-block; width: 10px; height: 10px }",
      {u8R"html(<div dir=rtl style="width: 200px">aa<i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div style="width: 200px">aa<span dir=rtl>cc)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>dd)html"
       u8R"html(</span>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px">aa<span dir=ltr>cc)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>dd)html"
       u8R"html(</span>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px"><i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } i { float: left; width: 10px; height: 10px }",
      {u8R"html(<div dir=rtl style="width: 200px">aa<i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px; display: flow-root">aa)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px"><i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i><p style="margin: 0">bb</p></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } i { float: right; width: 10px; height: 10px }",
      {u8R"html(<div dir=rtl style="width: 200px">aa<i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px; display: flow-root">aa)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px"><i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i><p style="margin: 0">bb</p></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(<div dir=rtl style="width: 200px"><span id=o style="margin-left: 20px; )html"
       u8R"html(padding-right: 5px; border-right: 2px solid">a)html"
       u8R"html(<span id=i dir=ltr style="margin-left: 7px; padding-right: 3px">b</span>c</span>)html"
       u8R"html(</div>)html",
       u8R"html(<div dir=rtl style="width: 200px; padding: 0 5px 0 15px; border-left: 3px solid">aa )html"
       u8R"html(bb<ul style="margin: 0; padding: 0 20px 0 10px"><li>aa</li></ul></div>)html"});
  }

  TEST_CASE("BlockLayout: static positions among blocks",
            "[Layout][BlockLayout][css-position-3:staticpos-rect]")
  {
    // An absolutely positioned box that would be inline-level goes where an empty line would start: aligned
    // and indented as its container's lines are, between its floats.
    CheckBlockLayoutScenes(
      u8R"html(#c { position: relative; width: 100px; height: 100px } #a { display: inline; )html"
      u8R"html(position: absolute; width: 50px; height: 20px } .f { width: 30px; height: 30px })html",
      {u8R"html(<div id=c style="text-align: center"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: right"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: right"></div><div id=a></div></div>)html",
       u8R"html(<div id=c dir=rtl><div style="height: 10px"></div><div class=f style="float: right">)html"
       u8R"html(</div><div id=a></div></div>)html",
       u8R"html(<div id=c dir=rtl style="text-align: center"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a></div></div>)html",
       u8R"html(<div id=c dir=rtl style="text-align: left"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-indent: 15px"><div style="height: 10px"></div><div id=a></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div id=c style="text-indent: 15px"><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: center"><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: center; writing-mode: vertical-rl">)html"
       u8R"html(<div style="width: 10px"></div><div class=f style="float: left"></div><div id=a>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div id=c style="text-align: right; writing-mode: vertical-rl">)html"
       u8R"html(<div style="width: 10px"></div><div class=f style="float: right"></div><div id=a>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div id=c style="text-align: justify; text-align-last: center">)html"
       u8R"html(<div style="height: 10px"></div><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: center"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a style="display: block"></div></div>)html",
       u8R"html(<div class=f style="float: left; height: 60px"></div><div>)html"
       u8R"html(<div id=c style="text-align: center"><div style="height: 10px"></div><div id=a>)html"
       u8R"html(</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(#c { position: relative; width: 100px; height: 100px } #a { display: inline; )html"
      u8R"html(position: absolute; width: 50px; height: 20px } .f { width: 30px; height: 30px })html",
      {u8R"html(<div id=c rect="0 0 100 100" style="text-indent: 15px"><div id=a rect="15 0 50 20">)html"
       u8R"html(</div><div style="height: 10px"></div></div>)html",
       u8R"html(<div id=c rect="0 0 110 110" style="text-align: center; padding: 5px">)html"
       u8R"html(<div style="margin-bottom: 10px; height: 5px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a rect="70 20 50 20"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: boxes with a ratio in flex containers",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio][css-flexbox-1]")
  {
    // A flex container's items are laid out in its ratio's height, which it then grows past for them, if its
    // minimum height is automatic.
    CheckBlockLayoutScenes(
      u8".f { display: flex; aspect-ratio: 2 } .b { width: 20px; height: 10px }",
      {u8R"html(<div class=f style="width: 100px"><div><div class=b></div></div></div>)html"
       u8R"html(<div class=f style="width: 100px; flex-wrap: wrap; align-content: stretch"><div>)html"
       u8R"html(<div class=b></div></div></div><div class=f style="width: 100px">)html"
       u8R"html(<div style="height: 80px"></div></div><div class=f style="width: 100px; min-height: )html"
       u8R"html(0"><div style="height: 80px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.f { display: flex; flex-direction: column; aspect-ratio: 2 } .b { width: 20px; )html"
      u8R"html(height: 10px })html",
      {u8R"html(<div class=f rect="0 0 100 50" style="width: 100px">)html"
       u8R"html(<div rect="0 0 100 50" style="flex: 1"><div class=b></div></div></div>)html"
       u8R"html(<div class=f rect="0 50 100 50" style="width: 100px">)html"
       u8R"html(<div rect="0 50 100 50" style="height: 80px"></div></div>)html"
       u8R"html(<div class=f rect="0 100 100 50" style="width: 100px; min-height: 0">)html"
       u8R"html(<div rect="0 100 100 50" style="height: 80px"></div></div>)html"
       u8R"html(<div class=f rect="0 150 100 50" style="width: 100px; min-height: 0">)html"
       u8R"html(<div rect="0 150 100 50" style="flex: 1; min-height: 0"><div style="height: 80px">)html"
       u8R"html(</div></div></div>)html"});
    // An item's ratio takes its size across from that along, or the other way round where that's definite;
    // its automatic minimum is at least the ratio's.
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-direction: column } .r { aspect-ratio: 1 }",
      {u8R"html(<div class=f style="width: 60px"><div class=r rect="0 0 60 60"></div></div>)html"
       u8R"html(<div class=f style="width: 60px; align-items: start">)html"
       u8R"html(<div class=r rect="0 60 40 40" style="width: 40px"></div></div>)html"
       u8R"html(<div class=f style="width: 60px"><div class=r rect="0 100 60 80">)html"
       u8R"html(<div style="height: 80px"></div></div></div><div class=f style="width: 60px">)html"
       u8R"html(<div class=r rect="0 180 60 60" style="min-height: 0"><div style="height: 80px">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=f style="width: 60px; height: 30px"><div class=r rect="0 0 60 60"></div>)html"
       u8R"html(</div><div class=f style="width: 60px; height: 30px">)html"
       u8R"html(<div class=r rect="0 30 60 30" style="min-height: 0"></div></div>)html"
       u8R"html(<div class=f style="width: 60px; height: 100px">)html"
       u8R"html(<div class=r rect="0 60 60 100" style="flex: 1"></div></div>)html"
       u8R"html(<div class=f style="width: 60px; height: 100px; align-items: start">)html"
       u8R"html(<div class=r rect="0 160 100 100" style="flex: 1"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; height: 60px } .r { aspect-ratio: 1 }",
      {u8R"html(<div class=f><div class=r rect="0 0 60 60"></div>)html"
       u8R"html(<div class=r rect="60 0 30 30" style="align-self: start; height: 30px"></div></div>)html"
       u8R"html(<div class=f style="width: 50px"><div class=r rect="0 60 60 60"></div></div>)html"
       u8R"html(<div class=f style="width: 50px"><div class=r rect="0 120 50 60" style="min-width: )html"
       u8R"html(0"></div></div><div class=f style="width: 200px">)html"
       u8R"html(<div class=r rect="0 180 200 200" style="flex: 1; align-self: start"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.f { display: flex; width: 100px; height: 100px } .r { aspect-ratio: 1; max-height: )html"
      u8R"html(40px })html",
      {u8R"html(<div class=f><div class=r rect="0 0 40 40"></div></div><div class=f>)html"
       u8R"html(<div class=r rect="0 100 20 20" style="align-self: start">)html"
       u8R"html(<div style="width: 20px; height: 20px"></div></div></div>)html"
       u8R"html(<div class=f style="flex-direction: column"><div class=r rect="0 200 100 40"></div>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("BlockLayout: boxes with a ratio in grids",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio][css-grid-2]")
  {
    // A definite or stretched height gives an item its width through the ratio, unless it's stretched across.
    CheckBlockLayoutScenes(
      u8".g { display: grid; grid: 80px / 100px } .r { aspect-ratio: 1 }",
      {u8R"html(<div class=g><div class=r></div></div><div class=g>)html"
       u8R"html(<div class=r style="height: 30px"></div></div><div class=g>)html"
       u8R"html(<div class=r style="width: 30px"></div></div><div class=g>)html"
       u8R"html(<div class=r style="justify-self: stretch"></div></div><div class=g>)html"
       u8R"html(<div class=r style="align-self: stretch; justify-self: start"></div></div>)html"
       u8R"html(<div class=g><div class=r style="align-self: start; justify-self: start">)html"
       u8R"html(<div style="width: 20px; height: 5px"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 100px; grid-template-columns: auto } .r { aspect-ratio: 2 )html"
      u8R"html(})html",
      {u8R"html(<div class=g rect="0 0 100 50"><div class=r rect="0 0 100 50"></div></div>)html"
       u8R"html(<div class=g rect="0 50 100 30"><div class=r rect="0 50 60 30" style="height: 30px">)html"
       u8R"html(</div></div><div class=g rect="0 80 100 70"><div class=r rect="0 80 100 70">)html"
       u8R"html(<div style="height: 70px"></div></div></div><div class=g rect="0 150 100 50">)html"
       u8R"html(<div class=r rect="0 150 100 50" style="min-height: 0"><div style="height: 70px">)html"
       u8R"html(</div></div></div>)html"});
    // A grid with a ratio stretches its rows to its height.
    CheckBlockLayoutScenes(
      u8".g { display: grid; aspect-ratio: 2; width: 100px }",
      {u8R"html(<div class=g><div></div></div><div class=g style="grid-template-rows: 1fr 1fr"><div>)html"
       u8R"html(</div><div></div></div><div class=g><div style="height: 80px"></div></div>)html"
       u8R"html(<div class=g style="min-height: 0"><div style="height: 80px"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: sizes limited through a ratio",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio-size-transfers]")
  {
    // Limits carry over to the other axis, below its own, and an automatic minimum goes above a maximum that
    // did.
    CheckBlockLayoutScenes(
      u8".r { aspect-ratio: 2; width: 100px }",
      {u8R"html(<div class=r style="max-height: 30px"></div><div class=r style="max-height: 30px">)html"
       u8R"html(<div style="height: 40px"></div></div><div class=r style="min-height: 70px"></div>)html"
       u8R"html(<div class=r style="width: auto; max-width: 80px"></div>)html"
       u8R"html(<div class=r style="width: auto; max-height: 20px"></div>)html"
       u8R"html(<div class=r style="width: auto; max-height: 20px"><div style="height: 40px"></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutScenes(
      u8".r { aspect-ratio: 2; float: left; clear: left }",
      {u8R"html(<div class=r style="height: 30px"></div><div class=r style="height: 30px; max-width: )html"
       u8R"html(40px"></div><div class=r style="min-height: 30px"></div>)html"
       u8R"html(<div class=r style="min-height: 30px; max-width: 40px"></div>)html"
       u8R"html(<div class=r style="max-height: 5px"><div style="width: 50px"></div></div>)html"
       u8R"html(<div class=r style="height: 10px"><div style="width: 50px"></div></div>)html"
       u8R"html(<div class=r style="height: 10px; min-width: 0"><div style="width: 50px"></div>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("BlockLayout: static positions across writing modes",
            "[Layout][BlockLayout][css-position-3:staticpos-rect]")
  {
    // A box perpendicular to its parent has the corner of its margin box there that its parent's lines and
    // blocks start from, right to left as well.
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; )html"
      u8R"html(width: 20px; height: 10px; margin: 1px 2px 3px 4px })html",
      {u8R"html(<div class=c dir=rtl><div class=a rect="78 1 20 10" style="writing-mode: )html"
       u8R"html(vertical-lr"></div></div><div class=c dir=rtl>)html"
       u8R"html(<div class=a rect="78 61 20 10" style="writing-mode: vertical-rl"></div></div>)html"
       u8R"html(<div class=c dir=rtl><div class=a rect="78 121 20 10" style="writing-mode: )html"
       u8R"html(sideways-lr"></div></div><div class=c dir=rtl><div class=a rect="78 181 20 10">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c dir=rtl style="writing-mode: vertical-lr">)html"
       u8R"html(<div class=a rect="4 47 20 10" style="writing-mode: horizontal-tb"></div></div>)html"
       u8R"html(<div class=c dir=rtl style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a rect="78 107 20 10" style="writing-mode: horizontal-tb"></div></div>)html"
       u8R"html(<div class=c style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a rect="78 121 20 10" style="writing-mode: horizontal-tb"></div></div>)html"
       u8R"html(<div class=c style="writing-mode: sideways-lr">)html"
       u8R"html(<div class=a rect="4 227 20 10" style="writing-mode: horizontal-tb"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px; padding: 5px } .a { position: )html"
      u8R"html(absolute })html",
      {u8R"html(<div class=c dir=rtl><div class=a rect="0 5 105 65" style="writing-mode: )html"
       u8R"html(vertical-lr; width: stretch; height: stretch"></div></div>)html"
       u8R"html(<div class=c dir=rtl style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a rect="0 70 105 65" style="writing-mode: horizontal-tb; width: stretch; )html"
       u8R"html(height: stretch"></div></div><div class=c dir=rtl style="writing-mode: vertical-lr">)html"
       u8R"html(<div class=a rect="5 185 105 20" style="writing-mode: horizontal-tb">aa aa aa aa aa)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("BlockLayout: containing blocks of inline boxes over several lines",
            "[Layout][BlockLayout][CSS2:visudet:containing-block-details]")
  {
    // They go from the inline box's start on its first line to its end on its last one, in its own direction.
    CheckBlockLayoutScenes(
      u8R"html(.c { width: 40px; height: 30px } span { position: relative } .a { position: )html"
      u8R"html(absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a style="top: 0; left: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="width: 50%; height: 100%; left: 0; top: 0"></b></span></div>)html"
       u8R"html(<div class=c dir=rtl>a<span>bb cc dd<b class=a style="top: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; left: 0"></b></span></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { width: 30px; height: 40px; writing-mode: vertical-lr } span { position: )html"
      u8R"html(relative } .a { position: absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a style="top: 0; left: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; right: 0"></b></span></div><div class=c dir=rtl>a)html"
       u8R"html(<span>bb cc dd<b class=a style="bottom: 0; left: 0"></b>)html"
       u8R"html(<b class=a style="top: 0; right: 0"></b></span></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { width: 30px; height: 40px; writing-mode: vertical-rl } span { position: )html"
      u8R"html(relative } .a { position: absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a style="top: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; left: 0"></b></span></div><div class=c dir=rtl>a)html"
       u8R"html(<span>bb cc dd<b class=a style="bottom: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="top: 0; left: 0"></b></span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 30px; height: 40px; writing-mode: sideways-lr } span { position: )html"
      u8R"html(relative } .a { position: absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a rect="0 25 5 5" style="bottom: 0; left: 0">)html"
       u8R"html(</b><b class=a rect="25 20 5 5" style="top: 0; right: 0"></b></span></div>)html"});
  }

  TEST_CASE("BlockLayout: blocks in inline boxes are laid out as blocks",
            "[Layout][BlockLayout][CSS2:visuren:anonymous-block-level]")
  {
    // With the lines around them, they're laid out as if the inline box weren't there: floats, clearance,
    // margins, positions and all.
    constexpr auto style = utf8_stringview {
      u8R"css(i { font-style: normal } .f { float: left; width: 50px; height: 30px } .r { float: right; width: 50px; )css"
      u8R"css(height: 30px } .a { position: absolute; width: 5px; height: 5px })css"};
    auto container = GENERATE(
      as<utf8_string> {}, u8R"html(<div>@</div>)html", u8R"html(<div style="padding: 3px 0">@</div>)html",
      u8R"html(<div style="margin: 7px 0 4px">@</div>zz)html",
      u8R"html(<div dir=rtl style="margin-trim: block-start block-end">@</div>zz)html");
    auto content = GENERATE(
      as<utf8_string> {},
      u8R"html(<i>aa</i><div class=f></div><div style="clear: left"><i>bb</i></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="overflow: hidden"><i>bb</i></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="overflow: hidden; width: 780px"><i>bb</i>)html"
      u8R"html(</div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="display: table; width: 100%"><i>bb</i></div>)html"
      u8R"html(<i>cc</i>)html",
      u8R"html(<div style="margin-top: 20px"></div><div style="margin-top: 100px"></div><i>text</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0 20px"></div><i>bb</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0 20px"></div><div style="margin: 15px 0 5px"><i>x)html"
      u8R"html(</i></div><i>bb</i>)html",
      u8R"html(<div style="margin: -10px 0 20px"></div><div style="margin: 15px 0 5px"><i>x</i>)html"
      u8R"html(</div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"></div>)html",
      u8R"html(<div style="margin: 10px 0"></div><div class=f></div>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="clear: left; margin: 5px 0"></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="clear: left; margin: 50px 0"><i>bb</i></div>)html"
      u8R"html(<i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="margin: 5px 0"><i>bb</i></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div style="margin: 5px 0"><div class=f></div><i>bb</i></div><i>cc</i>)html",
      u8R"html(<div style="margin: 5px 0"><div class=f></div></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0"></div><div class=f></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=f></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=f></div>)html"
      u8R"html(<div style="margin: 20px 0"><i>bb</i></div>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=a></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=a></div>)html"
      u8R"html(<div style="margin: 20px 0"><i>bb</i></div>)html",
      u8R"html(<div style="margin: 10px 0"></div><div class=a></div><div style="margin: 20px 0">)html"
      u8R"html(<i>bb</i></div>)html",
      u8R"html(<div class=f></div><div style="margin: 10px 0; overflow: hidden; width: 780px"><i>x)html"
      u8R"html(</i></div><i>bb</i>)html",
      u8R"html(<div class=f></div><div class=r></div><div style="margin: 10px 0; overflow: hidden">)html"
      u8R"html(<i>x</i></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0"><i>x</i></div>)html",
      u8R"html(<div style="margin: 10px 0"><div style="margin: 20px 0"></div></div><i>aa</i>)html",
      u8R"html(<div style="margin: 10px 0; padding: 1px"><div style="margin: 20px 0"></div></div>)html"
      u8R"html(<i>aa</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0 -5px"><i>x</i></div><i>aa</i>)html",
      u8R"html(<i>aa</i><div style="margin: -5px 0 -5px"><i>x</i></div><i>aa</i>)html",
      u8R"html(<i>aa</i><div style="margin: 0 auto; width: 100px"><i>x</i></div><i>aa</i>)html",
      u8R"html(<i>aa</i><div style="width: 50%; aspect-ratio: 2; max-height: min-content"><i>x</i>)html"
      u8R"html(</div><i>aa</i>)html");
    auto cut = container.find(u8'@');
    auto rects = [&](utf8_stringview start, utf8_stringview end)
    {
      auto body = container.substr(0, cut) + utf8_string(start) + content + utf8_string(end)
                  + container.substr(cut + 1);
      ResolverFixture fixture {BlockLayoutScene(style, body, NoQuirksDoctype)};
      List<utf8_string> rects;
      for (const auto &[element, rect] : BlockLayoutElementRects(*fixture.Document))
      {
        if (!element->HasAttribute(u8"inline"))
        {
          rects.push_back(rect);
        }
      }
      return rects;
    };
    CAPTURE(container, content);
    CHECK(rects(u8"<span inline>", u8"</span>") == rects(u8"", u8""));
  }

  TEST_CASE("BlockLayout: blocks in inline boxes match the render tree",
            "[Layout][BlockLayout][CSS2:visuren:anonymous-block-level]")
  {
    // Beside and below floats, their margins collapsing with each other's and their container's.
    CheckBlockLayoutScenes(
      u8"",
      {u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="clear: left">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="overflow: hidden">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="overflow: hidden; width: 780px">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="display: table; width: 100%">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div id=c style="padding-top: 1px"><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=a style="margin: 10px 0 20px"></div>bb</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=a style="margin: 10px 0 20px"></div>)html"
       u8R"html(<div id=b style="margin: 15px 0 5px">x</div>bb</span></div>)html",
       u8R"html(<div id=c><span><div id=a style="margin: -10px 0 20px"></div>)html"
       u8R"html(<div id=b style="margin: 15px 0 5px">x</div>bb</span></div>)html",
       u8R"html(<div id=p><div id=c><span><div id=a style="margin: 10px 0"></div></span></div>)html"
       u8R"html(</div>tt)html",
       u8R"html(<div id=p><div id=c><span><div id=a style="margin: 10px 0"></div>)html"
       u8R"html(<div id=f style="float: left; width: 50px; height: 30px"></div></span></div></div>tt)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="clear: left; margin: 5px 0"></div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="clear: left; margin: 50px 0">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=b style="margin: 5px 0">)html"
       u8R"html(<div id=f style="float: left; width: 50px; height: 30px"></div>bb</div>cc</span>)html"
       u8R"html(</div>)html",
       u8R"html(<div id=c><span><div id=b style="margin: 5px 0">)html"
       u8R"html(<div id=f style="float: left; width: 50px; height: 30px"></div></div>cc</span></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(text <div id=o style="display: inline-block; width: 100px">content<span>)html"
       u8R"html(<div id=d style="border: 3px solid; height: 20px"></div></span></div>)html",
       u8R"html(<span id=s style="border: 5px solid blue; border-left: none; border-right: none; )html"
       u8R"html(padding-right: 10px"><span id=b style="display: block">x</span></span>)html",
       u8R"html(<div style="width: 100px"><span dir=rtl><span id=b style="display: block; height: )html"
       u8R"html(20px; width: 80px; margin: 10px; border: 5px solid"></span></span></div>)html",
       u8R"html(<div><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div style="border: 1px solid"><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div><div id=a style="margin-top: 20px"></div><div id=b style="margin-top: 100px">)html"
       u8R"html(</div>text</div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0; direction: rtl }",
      {u8R"html(<span id=s style="border: 5px solid blue; border-left: none; border-right: none; )html"
       u8R"html(padding-right: 10px"><span id=b style="display: block">x</span></span>)html",
       u8R"html(<span id=s style="border: 5px solid blue; border-left: none; border-right: none; )html"
       u8R"html(padding-left: 10px"><span id=b style="display: block">x</span></span>)html"});
    CheckBlockLayoutRects(
      u8"",
      {u8R"html(<div id=c rect="0 0 800 40"><span>aa<div id=f rect="0 0 50 30" style="float: left; )html"
       u8R"html(width: 50px; height: 30px"></div><div id=b rect="0 15 800 10" style="margin: 5px )html"
       u8R"html(0">bb</div>cc</span></div>)html"});
    CheckBlockLayoutRects(
      u8"body { margin: 0 }",
      {u8R"html(<div dir=rtl style="width: 100px"><span dir=ltr>)html"
       u8R"html(<span id=b rect="0 10 90 30" style="display: block; height: 20px; width: 80px; )html"
       u8R"html(margin: 10px; border: 5px solid"></span></span></div>)html"});
    // In columns, where lines pushed into the next one take the blocks after them along.
    CheckBlockLayoutScenes(
      u8".m { width: 300px; columns: 3; column-gap: 0 }",
      {u8R"html(<div id=n class=m><span id=c>Text <div id=d class=b style="height: 45px"></div>)html"
       u8R"html(<div id=e class=b style="height: 45px"></div>after)html"
       u8R"html(<div id=f class=b style="height: 45px"></div></span></div>)html",
       u8R"html(<div id=n class=m>Text <div id=d class=b style="height: 45px"></div>)html"
       u8R"html(<div id=e class=b style="height: 45px"></div>after)html"
       u8R"html(<div id=f class=b style="height: 45px"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".m { width: 300px; columns: 3; column-gap: 0; height: 52px; column-fill: auto }",
      {u8R"html(<div id=n class=m>Text <div id=d class=b style="height: 45px"></div>)html"
       u8R"html(<div id=e class=b style="height: 45px"></div>after)html"
       u8R"html(<div id=f class=b style="height: 45px"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.m { width: 300px; columns: 3; column-gap: 0; height: 52px; column-fill: auto; )html"
      u8R"html(orphans: 1; widows: 1 })html",
      {u8R"html(<div id=n class=m>a<br>a<br>a<br>a<br>a<br>a<div id=f class=b style="height: 20px">)html"
       u8R"html(</div>zz</div>)html",
       u8R"html(<div id=n class=m>a<br>a<br>a<br>a<br>a<br>a<div id=f class=b style="height: 35px">x)html"
       u8R"html(<br>x<br>x</div>zz</div>)html"});
  }

  TEST_CASE("BlockLayout: boxes in quirks mode take percentage heights past their parents",
            "[Layout][BlockLayout][quirks]")
  {
    // A percentage height, or minimum or maximum one, goes past ancestors with auto heights, but not past a
    // flex or grid item that's stretched.
    CheckBlockLayoutScenes(
      u8R"html(body { margin: 0 } .p { height: 75%; min-height: 10px; width: 50px; display: )html"
      u8R"html(inline-block } .x { height: 50px; width: 50px; display: inline-block })html",
      {u8R"html(<div style="height: 80px"><div id=c style="display: flex; flex-direction: column">)html"
       u8R"html(<div id=e><div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: block"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: flow-root"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: inline-block"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: table"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: list-item"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><svg id=d viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="width: auto; height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="display: flex; align-items: start">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="float: left">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><svg id=d viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="width: auto; height: auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="display: flex; align-items: start">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="float: left">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><svg id=d viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="width: auto; height: auto; min-height: 50%; min-height: 150%">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="display: flex; align-items: start">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; min-height: 50%; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="float: left">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; min-height: 50%; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><div id=d style="max-height: 50%; min-height: )html"
       u8R"html(20%"><div style="height: 90px"></div></div></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><div id=d style="min-height: 20%"></div></div>)html"
       u8R"html(</div>)html"},
      u8"");
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0 } .p { height: 75%; min-height: 10px; width: 50px; display: )html"
      u8R"html(inline-block } .x { height: 50px; width: 50px; display: inline-block })html",
      {u8R"html(<div style="height: 80px"><div id=c rect="0 0 800 50" style="display: flex">)html"
       u8R"html(<div id=e rect="0 0 100 50"><div id=p rect="0 12.5 50 37.5" class=p></div>)html"
       u8R"html(<div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c rect="0 0 800 50" style="display: grid">)html"
       u8R"html(<div id=e rect="0 0 800 50"><div id=p rect="0 12.5 50 37.5" class=p></div>)html"
       u8R"html(<div class=x></div></div></div></div>)html"},
      u8"");
  }

  TEST_CASE("BlockLayout: canvases in table cells and lines", "[Layout][BlockLayout][css-tables-3]")
  {
    // Percentage heights are of the cell's height if it has one.
    CheckBlockLayoutScenes(
      u8"td { padding: 0 }",
      {u8R"html(<canvas id=d width=200 height=100></canvas>)html",
       u8R"html(<div style="height: 50px; line-height: 0">)html"
       u8R"html(<canvas id=d width=200 height=100 style="max-height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0"><img src="data:image/svg+xml,)html"
       u8R"html(<svg xmlns='http://www.w3.org/2000/svg' width='200' height='100'/>" id=d )html"
       u8R"html(style="max-height: 100%"></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; width: max-content">)html"
       u8R"html(<canvas id=d width=200 height=100 style="max-height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; width: max-content">)html"
       u8R"html(<canvas id=d width=200 height=100 style="height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d width=200 height=100 style="height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; display: table-cell">)html"
       u8R"html(<svg id=d width=200 height=100 viewBox="0 0 200 100" style="width: auto; height: )html"
       u8R"html(100%"></svg></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d width=200 height=100 style="height: 50%"></canvas></div>)html"});
    CheckBlockLayoutRects(
      u8"td { padding: 0 }",
      {u8R"html(<div style="line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d rect="0 0 200 100" width=200 height=100 style="height: 50%"></canvas>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d rect="0 0 200 100" width=200 height=100 style="max-height: 50%">)html"
       u8R"html(</canvas></div>)html"});
    // Rows align cells by their first lines, absolutely positioned boxes not counting.
    CheckBlockLayoutScenes(
      u8R"html(table { width: 100px; height: 100px; position: relative; line-height: 0; )html"
      u8R"html(border-spacing: 0 } td { vertical-align: baseline; width: 50px; padding: 0 } div { )html"
      u8R"html(width: 50px; height: 100px })html",
      {u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td><td id=e> )html"
       u8R"html(<div id=f style="position: absolute"></div> </td></table>)html",
       u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td><td id=e>)html"
       u8R"html(<div style="height: 0"></div><div id=f style="position: absolute"></div></td>)html"
       u8R"html(</table>)html",
       u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td><td id=e>)html"
       u8R"html(<div style="height: 10px"></div><div id=f style="position: absolute"></div></td>)html"
       u8R"html(</table>)html",
       u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td>)html"
       u8R"html(<td id=e style="padding-top: 5px"> <div id=f style="position: absolute"></div> </td>)html"
       u8R"html(</table>)html"});
    CheckBlockLayoutRects(
      u8R"html(table { width: 100px; height: 100px; position: relative; line-height: 0; )html"
      u8R"html(border-spacing: 0 } td { vertical-align: baseline; width: 50px; padding: 0 } div { )html"
      u8R"html(width: 50px; height: 100px })html",
      {u8R"html(<table id=t rect="0 0 100 100"><td id=c rect="0 0 50 100"> )html"
       u8R"html(<div id=d rect="0 0 50 100" style="display: inline-block"></div> </td>)html"
       u8R"html(<td id=e rect="50 0 50 100"><span></span><div id=f rect="50 0 50 100" )html"
       u8R"html(style="position: absolute"></div></td></table>)html"});
  }

  TEST_CASE("BlockLayout: percentages of items that shrink to fit",
            "[Layout][BlockLayout][css-sizing-3:percentage-sizing]")
  {
    // A maximum in percentages of a size that depends on it is no limit while that's measured.
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(<div style="inline-size: min-content"><svg width=100 height=100 style="writing-mode: )html"
       u8R"html(vertical-rl; block-size: 100%"></svg></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px">)html"
       u8R"html(<div id=o style="position: relative; min-width: 100%">)html"
       u8R"html(<div id=f style="position: absolute; display: flex; inset: 0"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="position: relative; max-width: 100%; max-height: )html"
       u8R"html(100%; contain: size; contain-intrinsic-size: 60px 60px; aspect-ratio: 1/1"></svg>)html"
       u8R"html(</div></div></div></div>)html",
       u8R"html(<div style="display: inline-block"><input type=range style="margin: 2px; height: )html"
       u8R"html(50%; min-height: min-content"></div><div style="display: inline-block">)html"
       u8R"html(<input type=range style="margin: 2px; max-height: 50%; min-height: min-content">)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: inline-block"><input type=range style="margin: 2px; height: )html"
       u8R"html(50%; min-height: auto"></div><div style="display: inline-block">)html"
       u8R"html(<input type=range style="margin: 2px; max-height: 50%; min-height: auto"></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="max-width: 100%; max-height: 100%; contain: size; )html"
       u8R"html(contain-intrinsic-size: 60px 60px; aspect-ratio: 1/1"></svg></div></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="contain: size; contain-intrinsic-size: 60px 60px; )html"
       u8R"html(aspect-ratio: 1/1"></svg></div></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="max-width: 100%; contain: size; )html"
       u8R"html(contain-intrinsic-size: 60px 60px"></svg></div></div>)html",
       u8R"html(<div style="float: left"><svg id=d viewBox="0 0 1 1" style="max-width: 100%; )html"
       u8R"html(contain: size; contain-intrinsic-size: 60px 60px"></svg></div>)html",
       u8R"html(<div style="float: left"><canvas id=d width=60 height=60 style="max-width: 100%">)html"
       u8R"html(</canvas></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<canvas id=d width=60 height=60 style="max-width: 100%"></canvas></div></div>)html",
       u8R"html(<div style="display: flex; width: 100px"><div id=w>)html"
       u8R"html(<canvas id=d width=60 height=60 style="max-width: 100%"></canvas></div></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } canvas { vertical-align: top }",
      {u8R"html(<div style="display: flex; flex-direction: column; width: 100px; height: 100px; )html"
       u8R"html(align-items: center"><div id=i style="max-height: 100%">)html"
       u8R"html(<canvas id=d width=200 height=200 style="max-height: 100%"></canvas></div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { margin: 0 }",
      {u8R"html(<div style="display: flex; flex-direction: column; width: 100px; height: 100px; )html"
       u8R"html(align-items: center"><div id=i rect="-50 0 200 100" style="max-height: 100%">)html"
       u8R"html(<svg id=d rect="-50 0 200 100" width=200 height=200 style="max-height: 100%"></svg>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div rect="0 0 200 202" style="inline-size: min-content">)html"
       u8R"html(<svg rect="0 0 100 200" width=200 height=200 style="writing-mode: vertical-rl; )html"
       u8R"html(max-block-size: 50%"></svg></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(#c { position: relative; width: 100px; height: 100px; display: flex } #c > div { )html"
      u8R"html(flex-grow: 1 } #i { display: flex; justify-content: center } span { display: )html"
      u8R"html(inline-block; inline-size: 50px; block-size: 10px })html",
      {u8R"html(<div id=c rect="0 0 100 100"><div id=i rect="10 10 40 100" style="margin: 10px; )html"
       u8R"html(height: 100px"><div id=a rect="-15 0 110 100" style="position: absolute; top: 0; )html"
       u8R"html(height: 100px"><span></span> <span></span></div></div><div style="height: 100px">)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("BlockLayout: repeated tracks fill a contained size",
            "[Layout][BlockLayout][css-grid-2:auto-repeat]")
  {
    // A grid with size containment repeats its tracks to fit its explicit size, no further.
    CheckBlockLayoutScenes(
      u8R"html(.g { display: grid; contain: size; contain-intrinsic-size: 70px 80px; width: )html"
      u8R"html(max-content; gap: 5px } .g > div { height: 100% })html",
      {u8R"html(<div class=g style="grid-template: repeat(auto-fit, 10px) / 3fr 4fr"><div></div>)html"
       u8R"html(<div></div><div></div><div></div><div></div><div></div></div>)html",
       u8R"html(<div class=g style="grid-template: 1fr 2fr / repeat(auto-fit, 15px)"><div></div>)html"
       u8R"html(<div></div><div></div><div></div><div></div><div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: percentage heights in table cells", "[Layout][BlockLayout][css-tables-3]")
  {
    // They're of a cell with a height of its own, in pixels, or of one in a table with a height, once its row
    // has one; otherwise they act as auto. Borders come on top of them.
    CheckBlockLayoutScenes(
      u8"td > * { height: 100%; box-sizing: border-box; margin: 0; padding: 0 }",
      {u8R"html(<table><tr><td style="height: 50%"><div style="width: 10px"></div>)html"
       u8R"html(<td style="height: 60px">b</table>)html",
       u8R"html(<table><tr><td style="height: 40px"><div style="overflow: auto; width: 10px"></div>)html"
       u8R"html(<td style="height: 60px">b</table>)html",
       u8R"html(<table style="height: 80px"><tr><td><div style="overflow: auto; width: 10px"></div>)html"
       u8R"html(<td style="height: 60px">b</table>)html"});
    CheckBlockLayoutRects(
      u8"td { border: 1px solid; padding: 2px }",
      {u8R"html(<table style="height: 80px"><tr><td><div rect="5 21.5 2 37" style="height: 50%; )html"
       u8R"html(border: 1px solid"></div><td style="vertical-align: baseline">x</table>)html",
       u8R"html(<table><tr><td style="height: 60px"><div rect="5 14 10 32" style="height: 50%; )html"
       u8R"html(border: 1px solid"></div>x</table>)html"});
    CheckBlockLayoutRects(
      u8"td > * { height: 100%; box-sizing: border-box; margin: 0; padding: 0 }",
      {u8R"html(<table><tr><td style="height: 50%"><button rect="3 26 14 14">a</button>)html"
       u8R"html(<td style="height: 60px">b</table>)html",
       u8R"html(<table><tr><td style="height: 50%"><div rect="3 33 10 0" style="overflow: auto; )html"
       u8R"html(width: 10px"></div><td style="height: 60px">b</table>)html"});
    // In quirks mode, they don't go past the cell from inside a block with an auto height.
    CheckBlockLayoutScenes(
      u8"td { border: 1px solid; padding: 0 } canvas { display: block }",
      {u8R"html(<table><tr><td style="height: 40px"><div style="height: 30px"><div>)html"
       u8R"html(<canvas width=10 height=8 style="height: 50%"></canvas></div></div><td><div>)html"
       u8R"html(<div style="height: 50%; border: 1px solid"></div></div></table>)html"},
      u8"");
    CheckBlockLayoutRects(
      u8"td { border: 1px solid; padding: 0 } canvas { display: block }",
      {u8R"html(<table><tr><td style="height: 50px"><canvas width=10 height=8 rect="3 14.5 31.25 25" )html"
       u8R"html(style="height: 50%"></canvas><td style="height: 50px"><div>)html"
       u8R"html(<canvas width=10 height=8 rect="38.25 23 10 8" style="height: 50%"></canvas></div>)html"
       u8R"html(</table>)html",
       u8R"html(<table style="height: 60px"><tr><td><canvas width=10 height=8 rect="3 16.5 33.75 27" )html"
       u8R"html(style="height: 50%"></canvas><td><div><canvas width=10 height=8 rect="17 26 10 8" )html"
       u8R"html(style="height: 50%"></canvas></div></table>)html",
       u8R"html(<div style="height: 100px"><table><tr><td><div>)html"
       u8R"html(<canvas width=10 height=8 rect="3 3 10 8" style="height: 50%"></canvas></div>)html"
       u8R"html(</table></div>)html"},
      u8"");
  }

  TEST_CASE("BlockLayout: absolutely positioned replaced boxes with only a ratio",
            "[Layout][BlockLayout][CSS2:visudet:abs-replaced-width]")
  {
    // One fills the space it has, between its insets or from its static position, and is as high as its ratio
    // makes it.
    CheckBlockLayoutRects(
      u8".c { position: relative; width: 300px; height: 200px } svg { position: absolute }",
      {u8R"html(<div class=c><svg viewBox="0 0 40 20" rect="20 0 280 140" style="left: 20px"></svg>)html"
       u8R"html(</div><div class=c><svg viewBox="0 0 40 20" rect="20 200 240 120" style="left: 20px; )html"
       u8R"html(right: 40px"></svg></div><div class=c><svg viewBox="0 0 40 20" rect="0 420 100 50" )html"
       u8R"html(style="top: 20px; height: 50px"></svg></div><div class=c>)html"
       u8R"html(<svg rect="20 600 300 150" style="left: 20px"></svg></div>)html"});
  }

  TEST_CASE("BlockLayout: first formatted lines", "[BlockLayout][css-pseudo-4:first-text-line]")
  {
    // The first block in the flow has its ancestors' first line, past floats and positioned boxes, whatever
    // formatting context it establishes.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l><i style="float:right">f</i><div id=a><span id=b>Text</span></div>)html"
       u8R"html(<div id=c><span id=d>Text</span></div></div>)html",
       u8R"html(<div class=l><i style="position:absolute">f</i><div id=a><div><span id=b>Text</span>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=l><div style="overflow:hidden"><span id=b>Text</span></div></div>)html"
       u8R"html(<div class=l><div style="display:flow-root"><span id=c>Text</span></div></div>)html"
       u8R"html(<div class=l><div style="contain:paint"><span id=d>Text</span></div></div>)html",
       u8R"html(<div class=l><div style="columns:2"><span id=b>Text</span></div></div><div class=l>)html"
       u8R"html(<span style="display:contents"><div><span id=c>Text</span></div></span></div>)html"});
    // Nothing after something else in the flow does: text, inline and atomic inline-level boxes, tables, flex
    // and grid containers, empty blocks and inline boxes, or a block it's nested in that does.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l>ab<div><span id=b>Text</span></div></div><div class=l><i id=c>ab</i>)html"
       u8R"html(<div><span id=d>Text</span></div></div><div class=l><img width=10 height=10><div>)html"
       u8R"html(<span id=e>Text</span></div></div>)html",
       u8R"html(<div class=l><i style="display:inline-block">ab</i><div><span id=b>Text</span></div>)html"
       u8R"html(</div><div class=l><table><tr><td><span id=c>ab</span></table><div><span id=d>Text)html"
       u8R"html(</span></div></div>)html",
       u8R"html(<div class=l><div style="display:flex"><span id=b>ab</span></div><div>)html"
       u8R"html(<span id=c>Text</span></div></div><div class=l><div style="display:grid">)html"
       u8R"html(<span id=d>ab</span></div><div><span id=e>Text</span></div></div>)html",
       u8R"html(<div class=l><div></div><div><span id=b>Text</span></div></div><div class=l><i></i>)html"
       u8R"html(<div><span id=c>Text</span></div></div><div class=l><br><div><span id=d>Text</span>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=l><div><span id=b>Text</span></div><div><div><span id=c>Text</span></div>)html"
       u8R"html(</div></div><div class=l><span style="display:contents">ab</span><div>)html"
       u8R"html(<span id=d>Text</span></div></div>)html",
       u8R"html(<div class=l style="display:list-item;list-style:inside '-'"><div><span id=b>Text)html"
       u8R"html(</span></div></div><div class=l style="display:list-item;list-style:inside none">)html"
       u8R"html(<div><span id=c>Text</span></div></div>)html",
       u8R"html(<span class=l style="display:inline-block" id=a>Text</span><div class=l>)html"
       u8R"html(<span style="display:inline-block" id=b>Text</span></div>)html"
       u8R"html(<div class=l style="display:flex"><span id=c>Text</span></div>)html"});
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px } .b::before { content: 'ab' }",
      {u8R"html(<div class="l b"><div><span id=b>Text</span></div></div><div class=l><div class=b>)html"
       u8R"html(<p><span id=c>Text</span></p></div></div>)html"});
    CheckBlockLayoutRects(
      u8".l::first-line { font-size: 26px } .a::after { content: 'Text'; display: block }",
      {u8R"html(<div class="l a" id=a rect="0 0 800 36">Text</div>)html"
       u8R"html(<div class="l a" id=b rect="0 36 800 26"></div>)html"});
  }

  TEST_CASE("BlockLayout: boxes on first lines inherit from them",
            "[BlockLayout][css-pseudo-4:first-line-inheritance]")
  {
    // Through elements with display: contents, rubies and their bases, and the quotes and text of generated
    // content; and an inline box or one with display: contents whose own ::first-line can't apply.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l><span style="display:contents">Text <b id=a>Text</b></span> )html"
       u8R"html(<span id=b>Text</span></div>)html"});
    CheckBlockLayoutScenes(
      u8"*::first-line { font-size: 26px }",
      {u8R"html(<div><i id=a>Text</i> <span style="display:contents"><i id=b>Text</i></span></div>)html"});
    CheckBlockLayoutRects(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l><span style="display:contents;font-size:10px">Text )html"
       u8R"html(<b id=a rect="50 13 40 10">Text</b></span> <span id=b rect="116 0 104 26">Text)html"
       u8R"html(</span></div><div class=l><span style="display:contents;word-spacing:9px">)html"
       u8R"html(<b id=c rect="0 26 87 26">a b</b> a <i id=d rect="183 26 26 26">b</i></span></div>)html",
       u8R"html(<div class=l><ruby id=a rect="0 5 104 26">Text<rt id=b rect="0 0 104 5">a</rt>)html"
       u8R"html(</ruby> <span id=c rect="130 5 104 26">Text</span></div><div class=l><ruby>)html"
       u8R"html(<rb id=d rect="0 36 104 26">Text</rb><rt>a</rt></ruby></div><div>a )html"
       u8R"html(<ruby id=e rect="20 67 40 10">Text<rt>a</rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.l::first-line { font-size: 26px } .q::before { content: open-quote } .q::after { )html"
      u8R"html(content: close-quote 'ab' })html",
      {u8R"html(<div class=l><span class=q id=a rect="0 0 208 26">Text</span></div><div class="l q">)html"
       u8R"html(<span id=b rect="26 26 104 26">Text</span></div>)html"});
    // A list marker keeps its style, on the line's baseline.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l style="display:list-item;list-style:inside decimal"><span id=a>Text)html"
       u8R"html(</span><i id=b style="display:inline-block;width:9px;height:9px"></i></div>)html"
       u8R"html(<div id=c>Text</div>)html"});
    // Nested ones, from the outermost in.
    CheckBlockLayoutScenes(
      u8".o::first-line { font-size: 26px } .i::first-line { font-size: 2em }",
      {u8R"html(<div class=o><div class=i><span id=a>Text</span></div></div><div class=o><div>ab)html"
       u8R"html(</div><div class=i><span id=b>Text</span></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.o::first-line { letter-spacing: 3px } .m::first-line { word-spacing: 9px } )html"
      u8R"html(.i::first-line { font-size: 26px })html",
      {u8R"html(<div class=o><div class=m><div class=i><span id=a>a b</span></div><div>)html"
       u8R"html(<span id=b>a b</span></div></div></div><div class=m><div><div class=i><span id=c>a b)html"
       u8R"html(</span></div></div></div>)html"});
  }

  // FIXME: An annotation is laid out before the line it goes over, in its ordinary style, so the line's
  // `::first-line` doesn't reach it.
  TEST_CASE("BlockLayout: a ruby annotation on a first line takes its style",
            "[!shouldfail][Layout][BlockLayout][css-pseudo-4:first-line-inheritance]")
  {
    CheckBlockLayoutRects(u8".l::first-line { font-size: 26px } rt { font-size: 50%; line-height: 1 }",
                          {u8R"html(<div class=l><ruby>Text<rt rect="0 0 104 13">a</rt></ruby></div>)html"});
  }

  TEST_CASE("BlockLayout: where a first letter is found",
            "[BlockLayout][css-pseudo-4:first-letter-application]")
  {
    // Past empty inline boxes and white space, and what isn't in the flow; and past an inside list marker,
    // even to the next block.
    CheckBlockLayoutScenes(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f><div style="overflow:hidden"><span id=a>Text</span></div></div>)html"
       u8R"html(<div class=f><div style="display:flow-root"><span id=b>Text</span></div></div>)html"
       u8R"html(<div class=f><span style="display:contents"></span><b id=c>Text</b></div>)html"});
    CheckBlockLayoutRects(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f><span></span><span id=a rect="0 16 60 10">Text</span></div>)html"
       u8R"html(<div class=f><b><i></i></b> <i id=b rect="0 46 60 10">Text</i></div><div class=f>)html"
       u8R"html(<i> </i><span id=c rect="0 76 60 10">Text</span></div>)html",
       u8R"html(<div class=f><i style="float:right">f</i><div><span id=a rect="0 16 60 10">Text)html"
       u8R"html(</span></div></div><div class=f><b></b><i style="position:absolute">f</i>)html"
       u8R"html(<span id=b rect="0 46 60 10">Text</span></div>)html",
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'">)html"
       u8R"html(<span id=a rect="10 16 60 10">Text</span></div>)html"
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><div>)html"
       u8R"html(<span id=b rect="0 56 60 10">Text</span></div></div>)html"
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><b></b>)html"
       u8R"html(<span id=c rect="10 86 60 10">Text</span></div>)html",
       u8R"html(<div class=f><ruby><span id=a rect="0 21 60 10">Text</span><rt>a</rt></ruby></div>)html"
       u8R"html(<div class=f><ruby><rb></rb><rt>a</rt></ruby><span id=b rect="5 51 60 10">Text)html"
       u8R"html(</span></div><div class=f><b><ruby><rb id=c rect="0 86 60 10">Text</rb><rt>a</rt>)html"
       u8R"html(</ruby></b></div>)html"});
    // But not past an empty block, or an empty inline box or a marker on a line before it, a line break, an
    // image or a box that isn't a block container.
    CheckBlockLayoutScenes(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f><div></div><span id=a>Text</span></div><div class=f><div></div><div>)html"
       u8R"html(<span id=b>Text</span></div></div><div class=f><b></b><div><span id=c>Text</span>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=f><br><span id=a>Text</span></div><div class=f><b><br></b><span id=b>Text)html"
       u8R"html(</span></div><div class=f><wbr><span id=c>Text</span></div><div class=f>)html"
       u8R"html(<img width=9 height=9><span id=d>Text</span></div>)html",
       u8R"html(<div class=f><i style="display:inline-block"></i><span id=a>Text</span></div>)html"
       u8R"html(<div class=f><div style="display:flex"><span id=b>a</span></div><span id=c>Text)html"
       u8R"html(</span></div><div class=f><table><tr><td><span id=d>a</span></table><span id=e>Text)html"
       u8R"html(</span></div>)html",
       u8R"html(<div class=f><div class=f></div><span id=a>Text</span></div><div class=f>)html"
       u8R"html(<div class=f><span id=b>ab</span></div><span id=c>Text</span></div>)html"});
    CheckBlockLayoutRects(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><div></div><div>)html"
       u8R"html(<span id=a rect="0 10 40 10">Text</span></div></div>)html"
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><b></b><div>)html"
       u8R"html(<span id=b rect="0 30 40 10">Text</span></div></div>)html"});
  }

  TEST_CASE("BlockLayout: a box with paint containment establishes a formatting context",
            "[BlockLayout][css-contain-2:containment-paint]")
  {
    CheckBlockLayoutScenes(
      u8R"html(.p { contain: paint } p { margin: 9px 0 } i { float: left; width: 50px; height: 40px )html"
      u8R"html(})html",
      {u8R"html(<div class=p id=a><p id=b>a</p></div><div class=p id=c><i></i></div><i></i>)html"
       u8R"html(<div class=p id=d>a</div>)html"});
  }

  TEST_CASE("BlockLayout: size query containers establish formatting contexts",
            "[BlockLayout][css-conditional-5:container-type]")
  {
    CheckBlockLayoutScenes(
      u8R"html(.p { container-type: inline-size } .z { container-type: size; height: 30px } p { )html"
      u8R"html(margin: 9px 0 } i { float: left; width: 50px; height: 40px })html",
      {u8R"html(<div class=p id=a><p id=b>a</p></div><div class=p id=c><i></i></div><i></i>)html"
       u8R"html(<div class=p id=d>a</div>)html",
       u8R"html(<div class=z id=a><p id=b>a</p></div><div class=z id=c><i></i></div><p id=e>b</p><i></i>)html"
       u8R"html(<div class=z id=d>a</div>)html"});
  }

  TEST_CASE("BlockLayout: size containment leaves out what boxes hold",
            "[BlockLayout][css-contain-2:containment-size]")
  {
    // A fieldset's legend too, on whose line it doesn't stand.
    CheckBlockLayoutScenes(
      u8"fieldset { contain: size; margin: 0 }",
      {u8R"html(<fieldset id=a style="border:0;padding:0"><legend>legend</legend>ab</fieldset>)html"
       u8R"html(<fieldset id=b style="min-height:9px"><legend>legend</legend>ab</fieldset>)html"
       u8R"html(<fieldset id=c style="overflow:scroll"><legend>legend</legend>ab</fieldset>)html"});
    CheckBlockLayoutRects(
      u8"fieldset { contain: size; display: inline-block; margin: 0; padding: 4px }",
      {u8R"html(<div id=a rect="0 0 800 10">ab<fieldset id=b rect="20 8 0 0" )html"
       u8R"html(style="border:0;padding:0"><legend>legend</legend></fieldset>)html"
       u8R"html(<span id=c rect="20 0 20 10">ab</span></div><div id=d rect="0 10 800 14">ab)html"
       u8R"html(<fieldset id=e rect="20 10 12 12"><legend>legend</legend></fieldset>)html"
       u8R"html(<span id=f rect="32 14 20 10">ab</span></div><div id=g rect="0 24 800 72">ab)html"
       u8R"html(<fieldset id=h rect="20 24 62 72" style="width:50px;height:60px"><legend>legend)html"
       u8R"html(</legend>ab</fieldset><span id=i rect="82 38 20 10">ab</span></div>)html"});
    // But not from what scrolls into view, with the padding below it.
    CheckBlockLayoutScenes(
      u8R"html(.s { contain: size; overflow: auto; width: 100px; height: 100px; padding-bottom: )html"
      u8R"html(50px })html",
      {u8R"html(<div class=s><div id=a style="height:120px"></div></div><div class=s>)html"
       u8R"html(<div id=b style="height:90px"></div></div><div class=s style="display:flex">)html"
       u8R"html(<div id=c style="height:120px;flex:1"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(textarea { contain: size; width: 50px; height: 50px; padding: 0 0 30px; line-height: )html"
      u8R"html(20px })html",
      {u8R"html(<textarea id=a></textarea>)html"});
  }

  TEST_CASE("BlockLayout: a box around a menu or button doesn't scroll to its text",
            "[BlockLayout][css-overflow-3:scrollable]")
  {
    CheckBlockLayoutScenes(
      u8".s { overflow: auto; width: 150px } select, input { width: 60px }",
      {u8R"html(<div class=s id=a><select id=b><option>Some text that's longer than it</option>)html"
       u8R"html(</select></div><div class=s id=c><input type=button value="Some text that's longer )html"
       u8R"html(than it" id=d></div><div class=s id=e><select id=f style="contain:size">)html"
       u8R"html(<option>Some text that's longer than it</option></select></div>)html"});
  }

  TEST_CASE("BlockLayout: a box without room across a scrollbar doesn't show it",
            "[BlockLayout][css-overflow-3:overflow-control]")
  {
    CheckBlockLayoutRects(
      u8".s { overflow: auto } i { position: absolute; width: 300px; height: 100px }",
      {u8R"html(<div style="width:200px"><div class=s id=a rect="0 0 200 0">)html"
       u8R"html(<div style="position:relative"><i></i></div></div></div><div style="width:200px">)html"
       u8R"html(<div class=s id=b rect="0 0 200 0"><div style="width:300px" id=c rect="0 0 300 0">)html"
       u8R"html(</div></div></div><div style="width:200px"><div class=s id=d rect="0 0 200 22">)html"
       u8R"html(<div style="width:300px;height:1px" id=e rect="0 0 300 1"></div></div></div>)html",
       u8R"html(<div class=s style="width:0;height:50px"><div id=a rect="0 0 50 90" )html"
       u8R"html(style="width:50px;height:90px"></div></div>)html"
       u8R"html(<div class=s style="width:0;height:50px;padding:1px">)html"
       u8R"html(<div id=b rect="1 51 50 90" style="width:50px;height:90px"></div></div>)html"
       u8R"html(<div class=s style="writing-mode:vertical-lr;height:200px">)html"
       u8R"html(<div id=c rect="0 102 0 300" style="height:300px"></div></div>)html"
       u8R"html(<div style="overflow:scroll;width:200px" id=d rect="0 302 200 21"></div>)html"});
  }

  TEST_CASE("BlockLayout: controls with size containment keep the sizes that aren't their content's",
            "[Layout][BlockLayout][css-contain-2:containment-size]")
  {
    // A text control's come from its columns and rows, a range's from its style and a file input's from its
    // text, but explicit ones count for them all.
    CheckBlockLayoutRects(
      u8"input, textarea { font: 10px Ahem; vertical-align: top } div * { contain: size }",
      {u8R"html(<div><textarea id=a rect="0 0 227 26"></textarea><input id=b rect="227 0 207 16">)html"
       u8R"html(</div><div><input type=range id=c rect="2 28 129 0">)html"
       u8R"html(<input type=file id=d rect="133 26 340 0"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(input, textarea { font: 10px Ahem; vertical-align: top } div * { contain: )html"
      u8R"html(inline-size })html",
      {u8R"html(<div><textarea id=a rect="0 0 227 26"></textarea><input id=b rect="227 0 207 16">)html"
       u8R"html(</div><div><input type=range id=c rect="2 28 129 20">)html"
       u8R"html(<input type=file id=d rect="133 26 340 19"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(input, textarea { font: 10px Ahem; vertical-align: top } div * { contain: size; )html"
      u8R"html(contain-intrinsic-size: 30px 40px })html",
      {u8R"html(<div><textarea id=a rect="0 0 36 46"></textarea><input id=b rect="36 0 36 46"></div>)html"
       u8R"html(<div><input type=range id=c rect="2 48 30 40">)html"
       u8R"html(<input type=file id=d rect="34 46 30 40"></div>)html"});
  }

  // FIXME: It's placed right below the float it clears, even partway down the line, over its text.
  TEST_CASE("BlockLayout: a cleared float that doesn't fit on its line goes below it",
            "[Layout][BlockLayout][css2:float-position]")
  {
    CheckBlockLayoutRects(
      u8"div { width: 90px; line-height: 20px } p { margin: 0 } i, b { float: left }",
      {u8R"html(<div><i style="width: 20px; height: 50px"></i><p>a<br>a<br>a)html"
       u8R"html(<b rect="0 60 40 10" style="clear: left; width: 40px; height: 10px"></b><br>a</p></div>)html"});
  }

  TEST_CASE("BlockLayout: text is transformed on first lines as they say",
            "[Layout][BlockLayout][css-pseudo-4:first-line-styling]")
  {
    // Lines break as wide as that has them, and what's left goes on as it is.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="40.90625 21 32.890625 17">Four</span> f)html"
       u8R"html(ive six <span rect="24 41 42.6875 17">seven</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">stra&#223;e <span rect="79.1)html"
       u8R"html(25 1 25.765625 17">&#64257;n</span> three <span rect="40.90625 21 22.234375 17">)html"
       u8R"html(&#233;t&#233;</span> five six seven</p></div>)html",
       u8R"html(<div class=t rect="0 0 120 60"><div rect="0 0 120 60"><p rect="0 0 120 60">one t)html"
       u8R"html(wo three four five six</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one<br>two <span rect="29.34)html"
       u8R"html(375 21 36.46875 17">three</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40"><span rect="0 1 76.4375 17">)html"
       u8R"html(one two</span> <span rect="0 21 68.484375 17">three four</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60"><i rect="0 0 50 30" style="f)html"
       u8R"html(loat:left;width:50px;height:30px"></i>one <span rect="50 21 24.890625 17">two</s)html"
       u8R"html(pan> three <span rect="0 41 27.5625 17">four</span> five</p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <b rect="39.109375 5 40 )html"
       u8R"html(10" style="display:inline-block;width:40px;height:10px"></b> <span rect="0 21 24)html"
       u8R"html(.890625 17">two</span> three <span rect="70.25 21 27.5625 17">four</span></p></d)html"
       u8R"html(iv>)html",
       u8R"html(<div class=t rect="0 0 120 20"><p rect="0 0 120 20">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <span rect="39.109375 1 )html"
       u8R"html(19.609375 17">&#1488;&#1489;</span> two <span rect="0 21 36.46875 17">three</spa)html"
       u8R"html(n></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: lowercase })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="31.140625 1 )html"
       u8R"html(24.890625 17">two</span> three <span rect="0 21 32.890625 17">Four</span> five s)html"
       u8R"html(ix <span rect="0 41 42.6875 17">seven</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: capitalize })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="34.6875 1 30)html"
       u8R"html(.21875 17">two</span> three <span rect="0 21 32.890625 17">Four</span> five six )html"
       u8R"html(<span rect="0 41 42.6875 17">seven</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">o<span rect="12.4375 1 17.79)html"
       u8R"html(6875 17">ne</span> <span rect="34.6875 1 30.21875 17">two</span> three<span rect)html"
       u8R"html(="36.46875 21 27.5625 17">four</span> five</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { width: max-content })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 135.10938 40">one two three<br>four)html"
       u8R"html(</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } .t::first-line { text-transform: uppercase })html",
      {u8R"html(<div class=t rect="0 0 120 80"><p rect="0 0 120 60">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three four five six</p><p rect="0 60 120 20">one <span re)html"
       u8R"html(ct="31.140625 61 24.890625 17">two</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p::first-letter { font-si)html"
      u8R"html(ze: 30px })html",
      {u8R"html(<div class=t rect="0 0 120 65"><p rect="0 0 120 65">one <span rect="50 6 37.3125)html"
       u8R"html( 17">two</span> three <span rect="40.90625 26 27.5625 17">four</span> five six</)html"
       u8R"html(p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { white-space: pre })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span>\A three<br><span rect="0 21 27.5625 17">four</span></p></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { word-break: break-all)html"
      u8R"html( })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">abcdefghijklmnop<span rect=")html"
       u8R"html(43.578125 21 14.21875 17">qr</span>stuvwxyz</p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">&#64257;&#64257;&#64257;&#64)html"
       u8R"html(257;&#64257;&#64257;&#64257;&#64257;&#64257;<span rect="8 21 8 17">&#64257;</spa)html"
       u8R"html(n>stuvwxyz</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { overflow-wrap: anywhe)html"
      u8R"html(re })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">abcdefghijklmnopqrst<span re)html"
       u8R"html(ct="70.25 21 16.890625 17">uv</span> wx</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-align: justify })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="82.671875 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="52 21 27.5625 17">four</span> five six<)html"
       u8R"html(/p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-align: right })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="82.671875 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="63.078125 21 27.5625 17">four</span> fi)html"
       u8R"html(ve six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-transform: capit)html"
      u8R"html(alize })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="46.234375 21 32.890625 17">four</span> )html"
       u8R"html(five six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { white-space: pre-wrap)html"
      u8R"html( })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one  <span rect="43.5625 1 3)html"
       u8R"html(7.3125 17">two</span> three  <span rect="45.359375 21 27.5625 17">four</span> fi)html"
       u8R"html(ve six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { direction: rtl })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <span rect="82.671875 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="63.078125 21 27.5625 17">four</span> fi)html"
       u8R"html(ve</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase; font-size: 20px })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="48.890625 -1)html"
       u8R"html( 46.640625 22">two</span> three <span rect="40.90625 21 27.5625 17">four</span> )html"
       u8R"html(five six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 240px; orphans: 1; widows: 1 })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 240 40">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="40.90625 21 27.5625 17">four</span> fiv)html"
       u8R"html(e six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-wrap: balance })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="40.90625 21 27.5625 17">four</span> fiv)html"
       u8R"html(e six seven</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { hyphens: manual })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one tw&shy;o th&shy;ree<span)html"
       u8R"html( rect="23.125 21 27.5625 17">four</span> five</p></div>)html"});
    // Chrome leaves out some values here, overrides what's in inline boxes, and has every line of the
    // content's intrinsic widths transformed.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: full-width })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="52 1 36 17">)html"
       u8R"html(two</span> three <span rect="36.46875 21 32.890625 17">Four</span> five six <spa)html"
       u8R"html(n rect="24 41 42.6875 17">seven</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase full-width })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="52 1 36 17">)html"
       u8R"html(two</span> three <span rect="36.46875 21 32.890625 17">Four</span> five six <spa)html"
       u8R"html(n rect="24 41 42.6875 17">seven</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p { text-transform: uppercase } p::first-line { text-transform: none )html"
      u8R"html(})html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="34.6875 1 24)html"
       u8R"html(.890625 17">two</span> three <span rect="0 21 45.328125 17">four</span> five six)html"
       u8R"html( seven</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } span { text-transform: lo)html"
      u8R"html(wercase })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="39.109375 1 )html"
       u8R"html(24.890625 17">TWO</span> three <span rect="40.90625 21 27.5625 17">FOUR</span> f)html"
       u8R"html(ive six seven</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { width: min-content })html",
      {u8R"html(<div class=t rect="0 0 120 80"><p rect="0 0 36.46875 80">one two three four</p><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { width: max-content })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 128.0625 40">one<br>four five six se)html"
       u8R"html(ven</p></div>)html"});
    // An inline box goes on with the word before it, white space is as it is without transforms, and text
    // breaks as wide as that on its first line only.
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: capita)html"
      u8R"html(lize })html",
      {u8R"html(<div class=p rect="0 0 800 20"><b rect="0 1 10.671875 17">a</b><span rect="10.67)html"
       u8R"html(1875 1 16.890625 17">bc</span> <i rect="32.015625 1 11.546875 17">d</i><u rect=")html"
       u8R"html(43.5625 1 13.34375 17">ef</u></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: full-w)html"
      u8R"html(idth } .p { width: min-content })html",
      {u8R"html(<div class=p rect="0 0 16.90625 80"><span>ab cd</span> <i rect="0 61 13.34375 17)html"
       u8R"html(">ef</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { width: min-content; overflow-wrap: anywhere })html",
      {u8R"html(<div class=p rect="0 0 10.671875 120"><span>abc def</span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: full-w)html"
      u8R"html(idth } .p { width: max-content })html",
      {u8R"html(<div class=p rect="0 0 104 20"><span rect="0 1 64 17">ab cd</span> <i rect="80 1)html"
       u8R"html( 24 17">ef</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { width: max-content; overflow-wrap: anywhere })html",
      {u8R"html(<div class=p rect="0 0 69.34375 20"><span rect="0 1 69.34375 17">abc def</span><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { width: min-content; float: left })html",
      {u8R"html(<div class=p rect="0 0 56.9375 60"><span>a bcdefgh ij</span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { white-space: pre-line; width: 100px })html",
      {u8R"html(<div class=p rect="0 0 100 40"><span rect="0 1 48.890625 17">ab&#9;cd&#10;</span)html"
       u8R"html(><i rect="0 21 35.578125 17">ef gh</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { white-space-collapse: preserve-spaces; width: 100px })html",
      {u8R"html(<div class=p rect="0 0 100 40"><span rect="0 1 73.78125 17">ab&#10;cd&#9;ef</spa)html"
       u8R"html(n> <i rect="0 21 45.34375 17">gh ij kl</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { white-space-collapse: preserve-spaces })html",
      {u8R"html(<div class=p rect="0 0 800 20"><span rect="0 1 73.78125 17">ab&#10;cd&#9;ef</spa)html"
       u8R"html(n><i rect="73.78125 1 24 17">gh</i></div>)html"});
    // Text that changes length is still all of the content it's from.
    ResolverFixture fixture {
      AhemDocument(u8"p::first-line { text-transform: uppercase }", u8"<p>\ufb01<b>a</b></p>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree).find(u8"\"\ufb01\"")
          != utf8_string::npos);
  }

  TEST_CASE("BlockLayout: floats that clear others partway down a line go below it",
            "[Layout][BlockLayout][css2:float-position]")
  {
    CheckBlockLayoutRects(
      u8R"html(div.t { width: 90px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i, b { )html"
      u8R"html(float: left })html",
      {u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><br><span rect="40)html"
       u8R"html( 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 40"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 40"><span rect="20 1 8.890625 17">a</span><b rect="0 50 40 )html"
       u8R"html(10" style='clear:left;width:40px;height:10px;'></b><br><span rect="20 21 8.89062)html"
       u8R"html(5 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><b rect="0 50 40 10" style='clear:left;width:)html"
       u8R"html(40px;height:10px;'></b><span rect="40 41 8.890625 17">a</span><br><span rect="0 )html"
       u8R"html(61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 35.59375 17">aaaa</span><b )html"
       u8R"html(rect="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><br><span rect=)html"
       u8R"html("40 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="60 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="20 40 40 10" style='clear:right;width:40px;height:10px;'></b><br><span rect=")html"
       u8R"html(0 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="50 60 40 10" style='clear:both;width:40px;height:10px;float:right'></b><br><s)html"
       u8R"html(pan rect="0 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b> <span>a b c d e f)html"
       u8R"html( g</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 60"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 60">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><b rect="40 60 20 )html"
       u8R"html(10" style='width:20px;height:10px'></b> <span rect="33.34375 41 48.03125 17">a b)html"
       u8R"html( c d</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 60" style='width:20px;height:60px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><br><span rect="40)html"
       u8R"html( 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 100"><i rect="0 0 20 45" style='width:20px;height:45px)html"
       u8R"html('></i><p rect="0 0 90 100">a<br>a<br><span rect="20 41 8.890625 17">a</span><b r)html"
       u8R"html(ect="0 60 40 30" style='clear:left;width:40px;height:30px;'></b><br><span>a a a )html"
       u8R"html(a a</span></p></div>)html"});
  }

  TEST_CASE("BlockLayout: ruby annotations go over or under everything in their base",
            "[Layout][BlockLayout][css-ruby-1:line-height]")
  {
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px })html",
      {u8R"html(<div class=c rect="0 0 200 84"><ruby rect="0 10 25 17"><div class=m rect="0 9 25)html"
       u8R"html( 75"></div><rt rect="0 0 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 120">x <ruby rect="12.4375 26 25 17"><div class=m rec)html"
       u8R"html(t="12.4375 25 25 75"></div><rt rect="12.4375 0 25 25"><div class=a rect="12.4375)html"
       u8R"html( 0 25 25"></div></rt></ruby> y<br><span rect="0 101 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 89"><ruby rect="0 70 25 17"><img rect="0 9 25 75" sty)html"
       u8R"html(le='width:25px;height:75px'><rt rect="0 0 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 105"><ruby rect="0 86 25 17"><div class=m rect="0 25 )html"
       u8R"html(25 75" style='vertical-align:baseline'></div><rt rect="0 0 25 25"><div class=a r)html"
       u8R"html(ect="0 0 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 100"><ruby rect="0 81 25 17"><div class=m rect="0 25 )html"
       u8R"html(25 75" style='vertical-align:bottom'></div><rt rect="0 0 25 25"><div class=a rec)html"
       u8R"html(t="0 0 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 45"><ruby rect="0 26 25 17"><div class=m rect="0 25 2)html"
       u8R"html(5 10" style='height:10px'></div><rt rect="0 0 25 25"><div class=a rect="0 0 25 2)html"
       u8R"html(5"></div></rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px } ruby { ruby-pos)html"
      u8R"html(ition: under })html",
      {u8R"html(<div class=c rect="0 0 200 84"><ruby rect="0 1 25 17"><div class=m rect="0 0 25 )html"
       u8R"html(75"></div><rt rect="0 75 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 43"><ruby rect="0 1 25 17">ab<rt rect="0 18 25 25"><d)html"
       u8R"html(iv class=a rect="0 18 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 84"><ruby rect="0 61 25 17"><img rect="0 0 25 75" sty)html"
       u8R"html(le='width:25px;height:75px'><rt rect="0 75 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 100"><ruby rect="0 61 25 17"><div class=m rect="0 0 2)html"
       u8R"html(5 75" style='vertical-align:baseline'></div><rt rect="0 75 25 25"><div class=a r)html"
       u8R"html(ect="0 75 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 100"><ruby rect="0 56 25 17"><div class=m rect="0 0 2)html"
       u8R"html(5 75" style='vertical-align:bottom'></div><rt rect="0 75 25 25"><div class=a rec)html"
       u8R"html(t="0 75 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 40"><ruby rect="0 1 25 17"><div class=m rect="0 0 25 )html"
       u8R"html(10" style='height:10px'></div><rt rect="0 15 25 25"><div class=a rect="0 15 25 2)html"
       u8R"html(5"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 75"><ruby rect="0 1 17.796875 17">ab<rt rect="0 18 17)html"
       u8R"html(.796875 9">cd</rt></ruby> <div class=m rect="22.234375 0 25 75"></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 40"><span style='line-height:40px'><ruby rect="0 11 1)html"
       u8R"html(7.796875 17">ab<rt rect="0 28 17.796875 9">cd</rt></ruby></span></div>)html"});
    // Chrome has annotations a little further into the text they're over, and moves what's aligned with the
    // line's top below them.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px })html",
      {u8R"html(<div class=c rect="0 0 200 44"><ruby rect="0 25 25 17">ab<rt rect="0 0 25 25"><d)html"
       u8R"html(iv class=a rect="0 0 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 65"><ruby rect="0 40 55.609375 17"><span rect="0 9 55)html"
       u8R"html(.609375 56" style='font-size:50px;line-height:1'>ab</span><rt rect="0 0 55.60937)html"
       u8R"html(5 9">cd</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 75"><ruby rect="0 9 17.796875 17">ab<rt rect="0 0 17.)html"
       u8R"html(796875 9">cd</rt></ruby> <div class=m rect="22.234375 0 25 75"></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 40"><span style='line-height:40px'><ruby rect="0 11 1)html"
       u8R"html(7.796875 17">ab<rt rect="0 2 17.796875 9">cd</rt></ruby></span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px } ruby { ruby-pos)html"
      u8R"html(ition: under })html",
      {u8R"html(<div class=c rect="0 0 200 120">x <ruby rect="12.4375 1 25 17"><div class=m rect)html"
       u8R"html(="12.4375 0 25 75"></div><rt rect="12.4375 75 25 25"><div class=a rect="12.4375 )html"
       u8R"html(75 25 25"></div></rt></ruby> y<br><span rect="0 101 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 65"><ruby rect="0 31 55.609375 17"><span rect="0 0 55)html"
       u8R"html(.609375 56" style='font-size:50px;line-height:1'>ab</span><rt rect="0 56 55.6093)html"
       u8R"html(75 9">cd</rt></ruby></div>)html"});
    // An empty base is as high as text in it would be.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px })html",
      {u8R"html(<div class=c rect="0 0 200 28"><ruby rect="0 9 4 17"><rt rect="0 0 4 9">x</rt></)html"
       u8R"html(ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 28">ab <ruby rect="17.796875 9 4 17"><rt rect="17.796)html"
       u8R"html(875 0 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 48"><ruby rect="0 9 4 17"><rb rect="0 9 0 17"></rb><r)html"
       u8R"html(t rect="0 0 4 9">x</rt></ruby> ab<br><span rect="0 29 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 28"><ruby rect="0 9 4 17"><span rect="0 9 0 17"></spa)html"
       u8R"html(n><rt rect="0 0 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 28"><ruby rect="0 9 4 17"> <rt rect="0 0 4 9">x</rt><)html"
       u8R"html(/ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } ruby { ruby-)html"
      u8R"html(position: under })html",
      {u8R"html(<div class=c rect="0 0 200 27"><ruby rect="0 1 4 17"><rt rect="0 18 4 9">x</rt><)html"
       u8R"html(/ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 27">ab <ruby rect="17.796875 1 4 17"><rt rect="17.796)html"
       u8R"html(875 18 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 47"><ruby rect="0 1 4 17"><rb rect="0 1 0 17"></rb><r)html"
       u8R"html(t rect="0 18 4 9">x</rt></ruby> ab<br><span rect="0 28 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 27"><ruby rect="0 1 4 17"><span rect="0 1 0 17"></spa)html"
       u8R"html(n><rt rect="0 18 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 27"><ruby rect="0 1 4 17"> <rt rect="0 18 4 9">x</rt>)html"
       u8R"html(</ruby></div>)html"});
    // A big first letter or raised text in the base counts, and so does ruby in ruby.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px })html",
      {u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 38 50.65625 17"><span )html"
       u8R"html(rect="0 38 50.65625 17">Text</span><rt rect="0 0 50.65625 9">a</rt></ruby></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 38 50.65625 17">Text<r)html"
       u8R"html(t rect="0 0 50.65625 9">a</rt></ruby></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><b><ruby rect="0 38 50.65625 17"><rb)html"
       u8R"html( rect="0 38 50.65625 17">Text</rb><rt rect="0 0 50.65625 9">a</rt></ruby></b></d)html"
       u8R"html(iv></div>)html",
       u8R"html(<div class=c rect="0 0 200 34.328125"><ruby rect="0 15.328125 17.796875 17"><spa)html"
       u8R"html(n rect="0 9 17.796875 17" style='vertical-align:super'>ab</span><rt rect="0 0 17)html"
       u8R"html(.796875 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 24"><ruby rect="0 2 8.890625 17"><span rect="0 9 8.89)html"
       u8R"html(0625 9" style='font-size:8px'>ab</span><rt rect="0 0 8.890625 9">x</rt></ruby></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } ruby { ruby-)html"
      u8R"html(position: under })html",
      {u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 29 50.65625 17"><span )html"
       u8R"html(rect="0 29 50.65625 17">Text</span><rt rect="0 53 50.65625 9">a</rt></ruby></div)html"
       u8R"html(></div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 29 50.65625 17">Text<r)html"
       u8R"html(t rect="0 53 50.65625 9">a</rt></ruby></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><b><ruby rect="0 29 50.65625 17"><rb)html"
       u8R"html( rect="0 29 50.65625 17">Text</rb><rt rect="0 53 50.65625 9">a</rt></ruby></b></)html"
       u8R"html(div></div>)html",
       u8R"html(<div class=c rect="0 0 200 30.328125"><ruby rect="0 7.328125 17.796875 17"><span)html"
       u8R"html( rect="0 1 17.796875 17" style='vertical-align:super'>ab</span><rt rect="0 21.32)html"
       u8R"html(8125 17.796875 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 26"><ruby rect="0 1 8.890625 17"><span rect="0 8 8.89)html"
       u8R"html(0625 9" style='font-size:8px'>ab</span><rt rect="0 17 8.890625 9">x</rt></ruby><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px })html",
      {u8R"html(<div class=c rect="0 0 200 37"><ruby rect="0 18 17.796875 17"><ruby rect="0 18 1)html"
       u8R"html(7.796875 17">ab<rt rect="0 9 17.796875 9">cd</rt></ruby><rt rect="0 0 17.796875 )html"
       u8R"html(9">ef</rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } .r { ruby-po)html"
      u8R"html(sition: under } .i { ruby-position: over })html",
      {u8R"html(<div class=c rect="0 0 200 37"><ruby class=r rect="0 9 17.796875 17"><ruby class)html"
       u8R"html(=i rect="0 9 17.796875 17">ab<rt rect="0 0 17.796875 9">cd</rt></ruby><rt rect=")html"
       u8R"html(0 26 17.796875 9">ef</rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } .r { ruby-po)html"
      u8R"html(sition: over } .i { ruby-position: under })html",
      {u8R"html(<div class=c rect="0 0 200 36"><ruby class=r rect="0 10 17.796875 17"><ruby clas)html"
       u8R"html(s=i rect="0 10 17.796875 17">ab<rt rect="0 27 17.796875 9">cd</rt></ruby><rt rec)html"
       u8R"html(t="0 1 17.796875 9">ef</rt></ruby></div>)html"});
    // On lines past the first, annotations over or under tall content take none of the line before or after.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .m { display: inline-bloc)html"
      u8R"html(k; vertical-align: top; width: 25px; height: 75px } .a { display: inline-block; )html"
      u8R"html(vertical-align: top; width: 25px; height: 25px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 46 25 17"><div class=m rect="0 45 25 75"></div><rt rect="0 20 25 25"><d)html"
       u8R"html(iv class=a rect="0 20 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 101 25 17"><div class=m rect="0 45 25 75" style='vertical-align:bottom')html"
       u8R"html(></div><rt rect="0 20 25 25"><div class=a rect="0 20 25 25"></div></rt></ruby></)html"
       u8R"html(div>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 46 50 17"><div class=m rect="0 45 25 75"></div><div class=m rect="25 80)html"
       u8R"html( 25 40" style='vertical-align:bottom;height:40px'></div><rt rect="0 20 50 25"><d)html"
       u8R"html(iv class=a rect="12.5 20 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 105"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 66 42.796875 17"><span rect="0 66 17.796875 17" style='line-height:60px)html"
       u8R"html('>ab</span><div class=m rect="17.796875 45 25 30" style='height:30px'></div><rt )html"
       u8R"html(rect="0 20 42.796875 25"><div class=a rect="8.890625 20 25 25"></div></rt></ruby)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .m { display: inline-bloc)html"
      u8R"html(k; vertical-align: top; width: 25px; height: 75px } .a { display: inline-block; )html"
      u8R"html(vertical-align: top; width: 25px; height: 25px } ruby { ruby-position: under })html",
      {u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 21 25 17"><div class=m rect="0 20 25 75"></div><rt rect="0 95 25 25"><d)html"
       u8R"html(iv class=a rect="0 95 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 76 25 17"><div class=m rect="0 20 25 75" style='vertical-align:bottom'>)html"
       u8R"html(</div><rt rect="0 95 25 25"><div class=a rect="0 95 25 25"></div></rt></ruby></d)html"
       u8R"html(iv>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 21 50 17"><div class=m rect="0 20 25 75"></div><div class=m rect="25 55)html"
       u8R"html( 25 40" style='vertical-align:bottom;height:40px'></div><rt rect="0 95 50 25"><d)html"
       u8R"html(iv class=a rect="12.5 95 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 83"><span rect="0 1 17.796875 17">ab</span><br><ruby )html"
       u8R"html(rect="0 41 42.796875 17"><span rect="0 41 17.796875 17" style='line-height:60px')html"
       u8R"html(>ab</span><div class=m rect="17.796875 20 25 30" style='height:30px'></div><rt r)html"
       u8R"html(ect="0 58 42.796875 25"><div class=a rect="8.890625 58 25 25"></div></rt></ruby>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("BlockLayout: formatted lines in formatting context roots",
            "[Layout][BlockLayout][css-inline-3:text-box-trim][css-pseudo-4:first-text-line]")
  {
    // Those in blocks are trimmed with what's around them; flex containers, grids and tables have none.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 200px; font: 16px/20px 'Liberation Sans'; text-box: trim-both cap al)html"
      u8R"html(phabetic } p { margin: 0 })html",
      {u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 200 11" style='display:flow-root'>)html"
       u8R"html(<p rect="0 0 200 11">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 200 35)html"
       u8R"html(" style='display:flow-root'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 16" style='display:flow-root'>)html"
       u8R"html(ab</div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 200 11" style='overflow:hidden'><p)html"
       u8R"html( rect="0 0 200 11">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 200 35)html"
       u8R"html(" style='overflow:hidden'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 16" style='overflow:hidden'>ab)html"
       u8R"html(</div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 200 11" style='contain:layout'><p )html"
       u8R"html(rect="0 0 200 11">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 200 35)html"
       u8R"html(" style='contain:layout'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 16" style='contain:layout'>ab<)html"
       u8R"html(/div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 26"><div rect="0 0 200 26" style='display:flow-root;p)html"
       u8R"html(adding:3px 0'><p rect="0 3 200 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 62"><p rect="0 0 200 16">ab</p><div rect="0 16 200 46)html"
       u8R"html(" style='display:flow-root;padding:3px 0'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 41"><div rect="0 0 200 26" style='display:flow-root;p)html"
       u8R"html(adding:3px 0'>ab</div><p rect="0 26 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 18"><div rect="0 0 200 18" style='display:flow-root;b)html"
       u8R"html(order:solid;border-width:0 0 2px'><p rect="0 0 200 16">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 58"><p rect="0 0 200 16">ab</p><div rect="0 16 200 42)html"
       u8R"html(" style='display:flow-root;border:solid;border-width:0 0 2px'>ab<br>ab</div></di)html"
       u8R"html(v>)html",
       u8R"html(<div class=t rect="0 0 200 33"><div rect="0 0 200 18" style='display:flow-root;b)html"
       u8R"html(order:solid;border-width:0 0 2px'>ab</div><p rect="0 18 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div rect="0 0 200 20" style='display:flex'><p re)html"
       u8R"html(ct="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 56"><p rect="0 0 200 16">ab</p><div rect="0 16 200 40)html"
       u8R"html(" style='display:flex'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 35"><div rect="0 0 200 20" style='display:flex'>ab</d)html"
       u8R"html(iv><p rect="0 20 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div rect="0 0 200 20" style='display:grid'><p re)html"
       u8R"html(ct="0 0 200 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 56"><p rect="0 0 200 16">ab</p><div rect="0 16 200 40)html"
       u8R"html(" style='display:grid'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 35"><div rect="0 0 200 20" style='display:grid'>ab</d)html"
       u8R"html(iv><p rect="0 20 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 0"><div rect="0 0 17.796875 20" style='float:left'><p)html"
       u8R"html( rect="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><p rect="0 0 200 11">ab</p><div rect="0 11 17.796)html"
       u8R"html(875 40" style='float:left'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 17.796875 20" style='float:left'>a)html"
       u8R"html(b</div><p rect="0 0 200 11">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 0"><div rect="0 0 17.796875 20" style='position:absol)html"
       u8R"html(ute'><p rect="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><p rect="0 0 200 11">ab</p><div rect="0 11 17.796)html"
       u8R"html(875 40" style='position:absolute'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 17.796875 20" style='position:abso)html"
       u8R"html(lute'>ab</div><p rect="0 0 200 11">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 -4 17.796875 20" style='display:inli)html"
       u8R"html(ne-block'><p rect="0 -4 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 17.796)html"
       u8R"html(875 40" style='display:inline-block'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 -4 17.796875 20" style='display:inli)html"
       u8R"html(ne-block'>ab</div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div rect="0 0 17.796875 20" style='display:table)html"
       u8R"html('><p rect="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 56"><p rect="0 0 200 16">ab</p><div rect="0 16 17.796)html"
       u8R"html(875 40" style='display:table'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 35"><div rect="0 0 17.796875 20" style='display:table)html"
       u8R"html('>ab</div><p rect="0 20 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 15"><div rect="0 0 200 0" style='display:flow-root'><)html"
       u8R"html(/div><p rect="0 0 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 24"><div rect="0 0 200 9" style='display:flow-root;he)html"
       u8R"html(ight:9px'></div><p rect="0 9 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 31" style='display:flow-root;t)html"
       u8R"html(ext-box:trim-start cap alphabetic'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 31"><div rect="0 0 200 31" sty)html"
       u8R"html(le='display:flow-root'><div rect="0 0 200 31" style='overflow:hidden'>ab<br>ab</)html"
       u8R"html(div></div></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div style='display:flex'><div rect="0 0 17.79687)html"
       u8R"html(5 20">ab</div></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 15"><div rect="0 0 200 15" style='overflow:auto;heigh)html"
       u8R"html(t:15px'>ab<br>ab</div></div>)html"});
    // Chrome has the float go up with the line, out of its containing block.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 200px; font: 16px/20px 'Liberation Sans'; text-box: trim-both cap al)html"
      u8R"html(phabetic } p { margin: 0 })html",
      {u8R"html(<div class=t rect="0 0 200 30"><div rect="0 0 200 30" style='display:flow-root'>)html"
       u8R"html(<i rect="0 0 20 30" style='float:left;width:20px;height:30px'></i>ab</div></div>)html"});
    // Also in what spans columns.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; columns: 2; column-gap: 20px; font: 16px/20px 'Liberation San)html"
      u8R"html(s' } p { margin: 0 })html",
      {u8R"html(<div class=c rect="0 0 200 66" style='text-box: trim-both cap alphabetic'><p rec)html"
       u8R"html(t="0 0 90 31">ab<br>ab</p><div style='column-span:all' rect="0 31 200 35"><div s)html"
       u8R"html(tyle='display:flow-root' rect="0 31 200 35">ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 71" style='text-box: trim-both cap alphabetic'><p rec)html"
       u8R"html(t="0 0 90 31">ab<br>ab</p><div style='column-span:all' rect="0 31 200 40"><div s)html"
       u8R"html(tyle='display:flex' rect="0 31 200 40">ab<br>ab</div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: content flows around the shapes of floats",
            "[Layout][BlockLayout][css-shapes-1:shape-outside-property]")
  {
    // Basic shapes and boxes with rounded corners, in every writing mode and direction.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: circle()html"
      u8R"html(40px at 30px 50px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="56.)html"
       u8R"html(453125 1 17.796875 17">ab</i><br><i rect="68.71875 21 17.796875 17">ab</i><br><i)html"
       u8R"html( rect="70 41 17.796875 17">ab</i><br><i rect="68.71875 61 17.796875 17">ab</i><b)html"
       u8R"html(r><i rect="56.453125 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab<)html"
       u8R"html(/i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: ellipse)html"
      u8R"html((30px 50px at 20% 70%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="0 1)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="41.390625 21 17.796875 17">ab</i><br><i rect=")html"
       u8R"html(47.5 41 17.796875 17">ab</i><br><i rect="48.390625 61 17.796875 17">ab</i><br><i)html"
       u8R"html( rect="48.015625 81 17.796875 17">ab</i><br><i rect="43.28125 101 17.796875 17">)html"
       u8R"html(ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: inset(1)html"
      u8R"html(0px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20px)html"
      u8R"html( 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="71 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="72 21 17.796875 17">ab</i><br><i rect="72 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="72 61 17.796875 17">ab</i><br><i rect="72 81 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: polygon)html"
      u8R"html((0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="46 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="92 21 17.796875 17">ab</i><br><i rect="92 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="72.3125 61 17.796875 17">ab</i><br><i rect="52.)html"
       u8R"html(625 81 17.796875 17">ab</i><br><i rect="32.9375 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: circle()html"
      u8R"html() content-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="0 1)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="70.28125 21 17.796875 17">ab</i><br><i rect="7)html"
       u8R"html(2 41 17.796875 17">ab</i><br><i rect="70.28125 61 17.796875 17">ab</i><br><i rec)html"
       u8R"html(t="0 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: inset(1)html"
      u8R"html(0%) padding-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="70.)html"
       u8R"html(6875 1 17.796875 17">ab</i><br><i rect="70.6875 21 17.796875 17">ab</i><br><i re)html"
       u8R"html(ct="70.6875 41 17.796875 17">ab</i><br><i rect="70.6875 61 17.796875 17">ab</i><)html"
       u8R"html(br><i rect="70.6875 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</)html"
       u8R"html(i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: circle)html"
      u8R"html((40px at 30px 50px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: ellips)html"
      u8R"html(e(30px 50px at 20% 70%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: inset()html"
      u8R"html(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20p)html"
      u8R"html(x 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: polygo)html"
      u8R"html(n(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: circle)html"
      u8R"html(() content-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: inset()html"
      u8R"html(10%) padding-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: margin)html"
      u8R"html(-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: paddin)html"
      u8R"html(g-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: conten)html"
      u8R"html(t-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: left; shape-outside: inset(1)html"
      u8R"html(0px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20px)html"
      u8R"html( 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="182)html"
       u8R"html(.20312 1 17.796875 17">ab</i><br><i rect="182.20312 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="182.20312 41 17.796875 17">ab</i><br><i rect="182.20312 61 17.796875 17")html"
       u8R"html(>ab</i><br><i rect="182.20312 81 17.796875 17">ab</i><br><i rect="182.20312 101 )html"
       u8R"html(17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: left; shape-outside: polygon)html"
      u8R"html((0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="182)html"
       u8R"html(.20312 1 17.796875 17">ab</i><br><i rect="182.20312 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="182.20312 41 17.796875 17">ab</i><br><i rect="182.20312 61 17.796875 17")html"
       u8R"html(>ab</i><br><i rect="182.20312 81 17.796875 17">ab</i><br><i rect="182.20312 101 )html"
       u8R"html(17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: right; shape-outside: inset()html"
      u8R"html(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20p)html"
      u8R"html(x 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="9)html"
       u8R"html(5.203125 1 17.796875 17">ab</i><br><i rect="95.203125 21 17.796875 17">ab</i><br)html"
       u8R"html(><i rect="95.203125 41 17.796875 17">ab</i><br><i rect="95.203125 61 17.796875 1)html"
       u8R"html(7">ab</i><br><i rect="98.65625 81 17.796875 17">ab</i><br><i rect="182.20312 101)html"
       u8R"html( 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: right; shape-outside: polygo)html"
      u8R"html(n(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="9)html"
       u8R"html(0.203125 1 17.796875 17">ab</i><br><i rect="96.015625 21 17.796875 17">ab</i><br)html"
       u8R"html(><i rect="101.84375 41 17.796875 17">ab</i><br><i rect="107.671875 61 17.796875 1)html"
       u8R"html(7">ab</i><br><i rect="113.5 81 17.796875 17">ab</i><br><i rect="119.328125 101 17)html"
       u8R"html(.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 0 17 17.796875">ab</i><br><i rect="262 88 17 17.796875">ab</i><br><i rect="24)html"
       u8R"html(2 88 17 17.796875">ab</i><br><i rect="222 87.921875 17 17.796875">ab</i><br><i r)html"
       u8R"html(ect="202 82.625 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 60.3125 17 17.796875">ab</i><br><i rect="262 80.640625 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 100.953125 17 17.796875">ab</i><br><i rect="222 103 17 17.796875">)html"
       u8R"html(ab</i><br><i rect="202 41.1875 17 17.796875">ab</i><br><i rect="182 0 17 17.7968)html"
       u8R"html(75">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 182.20312 17 17.796875">ab</i><br><i rect="262 89.203125 17 17.796875">ab</)html"
       u8R"html(i><br><i rect="242 89.203125 17 17.796875">ab</i><br><i rect="222 89.203125 17 1)html"
       u8R"html(7.796875">ab</i><br><i rect="202 91.59375 17 17.796875">ab</i><br><i rect="182 1)html"
       u8R"html(82.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 110.5 17 17.796875">ab</i><br><i rect="262 101.796875 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 93.109375 17 17.796875">ab</i><br><i rect="222 84.40625 17 17.796)html"
       u8R"html(875">ab</i><br><i rect="202 79.203125 17 17.796875">ab</i><br><i rect="182 182.2)html"
       u8R"html(0312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 8)html"
       u8R"html(5.984375 17 17.796875">ab</i><br><i rect="22 88 17 17.796875">ab</i><br><i rect=)html"
       u8R"html("42 88 17 17.796875">ab</i><br><i rect="62 88 17 17.796875">ab</i><br><i rect="8)html"
       u8R"html(2 0 17 17.796875">ab</i><br><i rect="102 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 6)html"
       u8R"html(8.65625 17 17.796875">ab</i><br><i rect="22 103 17 17.796875">ab</i><br><i rect=)html"
       u8R"html("42 92.828125 17 17.796875">ab</i><br><i rect="62 72.515625 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="82 52.1875 17 17.796875">ab</i><br><i rect="102 0 17 17.796875">ab<)html"
       u8R"html(/i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="22 0 17 17.796875">ab</i><br><i rect="42 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="62 0 17 17.796875">ab</i><br><i rect="82 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="102 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="22 0 17 17.796875">ab</i><br><i rect="42 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="62 0 17 17.796875">ab</i><br><i rect="82 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="102 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="22 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="42 182.20312 17 17.796875">ab</i><br><i rect="62 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="82 182.20312 17 17.796875">ab</i><br><i rect="102 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="22 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="42 182.20312 17 17.796875">ab</i><br><i rect="62 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="82 182.20312 17 17.796875">ab</i><br><i rect="102 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 89.515625 17 17.796875">ab</i><br><i rect="22 89.203125 17 17.796875">ab</i><br)html"
       u8R"html(><i rect="42 89.203125 17 17.796875">ab</i><br><i rect="62 89.203125 17 17.79687)html"
       u8R"html(5">ab</i><br><i rect="82 182.20312 17 17.796875">ab</i><br><i rect="102 182.2031)html"
       u8R"html(2 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 79.203125 17 17.796875">ab</i><br><i rect="22 87.890625 17 17.796875">ab</i><br)html"
       u8R"html(><i rect="42 96.59375 17 17.796875">ab</i><br><i rect="62 105.28125 17 17.796875)html"
       u8R"html(">ab</i><br><i rect="82 113.984375 17 17.796875">ab</i><br><i rect="102 182.20312)html"
       u8R"html( 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 89.53125 17 17.796875">ab</i><br><i rect="21 89.203125 17 17.796875">ab</i><br>)html"
       u8R"html(<i rect="41 89.203125 17 17.796875">ab</i><br><i rect="61 89.203125 17 17.796875)html"
       u8R"html(">ab</i><br><i rect="81 182.20312 17 17.796875">ab</i><br><i rect="101 182.20312)html"
       u8R"html( 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 79.203125 17 17.796875">ab</i><br><i rect="21 87.90625 17 17.796875">ab</i><br>)html"
       u8R"html(<i rect="41 96.609375 17 17.796875">ab</i><br><i rect="61 105.296875 17 17.796875)html"
       u8R"html(">ab</i><br><i rect="81 114 17 17.796875">ab</i><br><i rect="101 182.20312 17 17)html"
       u8R"html(.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="21 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="41 182.20312 17 17.796875">ab</i><br><i rect="61 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="81 182.20312 17 17.796875">ab</i><br><i rect="101 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="21 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="41 182.20312 17 17.796875">ab</i><br><i rect="61 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="81 182.20312 17 17.796875">ab</i><br><i rect="101 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="21 0 17 17.796875">ab</i><br><i rect="41 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="61 0 17 17.796875">ab</i><br><i rect="81 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="101 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="21 0 17 17.796875">ab</i><br><i rect="41 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="61 0 17 17.796875">ab</i><br><i rect="81 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="101 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 8)html"
       u8R"html(6 17 17.796875">ab</i><br><i rect="21 88 17 17.796875">ab</i><br><i rect="41 88 )html"
       u8R"html(17 17.796875">ab</i><br><i rect="61 88 17 17.796875">ab</i><br><i rect="81 0 17 )html"
       u8R"html(17.796875">ab</i><br><i rect="101 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 6)html"
       u8R"html(8.671875 17 17.796875">ab</i><br><i rect="21 103 17 17.796875">ab</i><br><i rect)html"
       u8R"html(="41 92.84375 17 17.796875">ab</i><br><i rect="61 72.53125 17 17.796875">ab</i><)html"
       u8R"html(br><i rect="81 52.203125 17 17.796875">ab</i><br><i rect="101 0 17 17.796875">ab)html"
       u8R"html(</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 0 17 17.796875">ab</i><br><i rect="262 88 17 17.796875">ab</i><br><i rect="24)html"
       u8R"html(2 88 17 17.796875">ab</i><br><i rect="222 87.921875 17 17.796875">ab</i><br><i r)html"
       u8R"html(ect="202 82.625 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 60.3125 17 17.796875">ab</i><br><i rect="262 80.640625 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 100.953125 17 17.796875">ab</i><br><i rect="222 103 17 17.796875">)html"
       u8R"html(ab</i><br><i rect="202 41.1875 17 17.796875">ab</i><br><i rect="182 0 17 17.7968)html"
       u8R"html(75">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 182.20312 17 17.796875">ab</i><br><i rect="262 89.203125 17 17.796875">ab</)html"
       u8R"html(i><br><i rect="242 89.203125 17 17.796875">ab</i><br><i rect="222 89.203125 17 1)html"
       u8R"html(7.796875">ab</i><br><i rect="202 91.59375 17 17.796875">ab</i><br><i rect="182 1)html"
       u8R"html(82.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 110.5 17 17.796875">ab</i><br><i rect="262 101.796875 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 93.109375 17 17.796875">ab</i><br><i rect="222 84.40625 17 17.796)html"
       u8R"html(875">ab</i><br><i rect="202 79.203125 17 17.796875">ab</i><br><i rect="182 182.2)html"
       u8R"html(0312 17 17.796875">ab</i></div>)html"});
    // Margins round shapes, floats on lines, and boxes that establish formatting contexts, which keep clear
    // of the whole float.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; shape-outside: polygon(0 0, 30px 0, 30px 100%, 0 100%); shape-margin: 8px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><div class=f)html"
       u8R"html( rect="96 5 78 40" style='height:30px'></div><i rect="130 1 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="130 21 17.796875 17">ab</i><br><i rect="130 41 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="38 61 17.796875 17">ab</i><br><i rect="38 81 17.796875 17">ab</i><b)html"
       u8R"html(r><i rect="38 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; shape-outside: inset(0 40px 0 0) })html",
      {u8R"html(<div class=c rect="0 0 200 40"><div class=f rect="4 5 78 90"></div><div rect="92)html"
       u8R"html( 0 108 40" style='overflow:hidden'>ab<br>ab</div></div>)html",
       u8R"html(<div class=c rect="0 0 200 143"><div class=f rect="4 5 78 90"></div><div rect="0)html"
       u8R"html( 103 150 40" style='overflow:hidden;width:150px'>ab<br>ab</div></div>)html",
       u8R"html(<div class=c rect="0 0 200 26"><div class=f rect="4 5 78 90"></div><table rect=")html"
       u8R"html(92 0 23.796875 26"><tr><td>ab</table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; zoom: 2; shape-outside: inset(5px 20px 5px 0); shape-margin: 2px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="8 10 156 180"></div><i rect=")html"
       u8R"html(148 1 17.796875 17">ab</i><br><i rect="148 21 17.796875 17">ab</i><br><i rect="1)html"
       u8R"html(48 41 17.796875 17">ab</i><br><i rect="148 61 17.796875 17">ab</i><br><i rect="1)html"
       u8R"html(48 81 17.796875 17">ab</i><br><i rect="148 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("52.359375 1 8 17">x</i> <i rect="64.796875 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); shape-margin:)html"
      u8R"html( 10px; })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("60 1 8 17">x</i> <i rect="72.4375 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: inset(0 20px 0 0); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("40 1 8 17">x</i> <i rect="52.4375 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: inset(30px 20px 0 0); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="0 1 8 17">x</i><span class=f rect="0 )html"
       u8R"html(0 60 80"></span> <i rect="12.4375 1 8 17">y</i></p></div>)html",
       u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("0 1 8 17">x</i> <i rect="12.4375 1 8 17">y</i></p></div>)html"});
    // The corners of margin, padding and content boxes follow from the margins and edges, unlike in Chrome.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: margin-)html"
      u8R"html(box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="92 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="92 21 17.796875 17">ab</i><br><i rect="92 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="92 61 17.796875 17">ab</i><br><i rect="88.75 81)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="67.5625 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: padding)html"
      u8R"html(-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="78 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="78 21 17.796875 17">ab</i><br><i rect="78 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="78 61 17.796875 17">ab</i><br><i rect="73.60937)html"
       u8R"html(5 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: content)html"
      u8R"html(-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="72 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="72 21 17.796875 17">ab</i><br><i rect="72 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="72 61 17.796875 17">ab</i><br><i rect="68 81 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    // Chrome leaves text before a float on its line where it was, over the float's shape.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; shape-outside: circle(); shape-margin: 10% })html",
      {u8R"html(<div class=c rect="0 0 200 140"><p><i rect="92 1 8 17">x</i><span class=f rect=")html"
       u8R"html(4 5 78 90"></span> y</p><i rect="92 21 17.796875 17">ab</i><br><i rect="92 41 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="92 61 17.796875 17">ab</i><br><i rect="92 81 17.7)html"
       u8R"html(96875 17">ab</i><br><i rect="90.75 101 17.796875 17">ab</i><br><i rect="0 121 17)html"
       u8R"html(.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="52.359375 1 8 17">x</i><span class=f )html"
       u8R"html(rect="0 0 60 80"></span> <i rect="64.796875 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); shape-margin:)html"
      u8R"html( 10px; })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="60 1 8 17">x</i><span class=f rect="0)html"
       u8R"html( 0 60 80"></span> <i rect="72.4375 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: inset(0 20px 0 0); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="40 1 8 17">x</i><span class=f rect="0)html"
       u8R"html( 0 60 80"></span> <i rect="52.4375 1 8 17">y</i></p></div>)html"});
  }

  TEST_CASE("BlockLayout: a float's shape goes on across columns",
            "[Layout][BlockLayout][css-shapes-1:shape-outside-property][css-break-3:break-decoration]")
  {
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f {  })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="60 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="60 21 17.796875 17">ab</i><br><i rect="60 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="60 61 17.796875 17">ab</i><br><i rect="60 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="180 1 17.796875 17">ab</i><br><i rect="180 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="180 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="40 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="40 21 17.796875 17">ab</i><br><i rect="40 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="40 61 17.796875 17">ab</i><br><i rect="40 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="160 1 17.796875 17">ab</i><br><i rect="160 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="160 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { float: right; shape-outside: i)html"
      u8R"html(nset(0 0 0 20px); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="0 1 17.796875 17">ab)html"
       u8R"html(</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.796875 17">ab</i><br>)html"
       u8R"html(<i rect="120 1 17.796875 17">ab</i><br><i rect="120 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="120 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0); margin: 10px; })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="60 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="60 21 17.796875 17">ab</i><br><i rect="60 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="60 61 17.796875 17">ab</i><br><i rect="60 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="180 1 17.796875 17">ab</i><br><i rect="180 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="180 41 17.796875 17">ab</i><br><i rect="180 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0); box-decoration-break: clone; border: 5px solid; })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="50 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="50 21 17.796875 17">ab</i><br><i rect="50 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="50 61 17.796875 17">ab</i><br><i rect="50 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="170 1 17.796875 17">ab</i><br><i rect="170 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="170 41 17.796875 17">ab</i><br><i rect="170 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0) })html",
      {u8R"html(<div class=c rect="0 0 220 100"><p>ab<br>ab</p><div class=f></div><i rect="40 41)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="40 61 17.796875 17">ab</i><br><i rect="40 81 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="160 1 17.796875 17">ab</i><br><i rect="160 21 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="160 41 17.796875 17">ab</i><br><i rect="160 61 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="160 81 17.796875 17">ab</i><br><i rect="240 1 17.)html"
       u8R"html(796875 17">ab</i></div>)html"});
    // It's the unbroken float's, sliced; Chrome makes one for each piece.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 30)html"
      u8R"html(px 0); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="40 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="40 21 17.796875 17">ab</i><br><i rect="40 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="40 61 17.796875 17">ab</i><br><i rect="40 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="160 1 17.796875 17">ab</i><br><i rect="160 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="120 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: polygon(0 0, 60)html"
      u8R"html(px 0, 0 160px); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="60 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="52.5 21 17.796875 17">ab</i><br><i rect="45 41 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="37.5 61 17.796875 17">ab</i><br><i rect="30 81 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="142.5 1 17.796875 17">ab</i><br><i rect="135 21 17.796875 17">)html"
       u8R"html(ab</i><br><i rect="127.5 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17)html"
       u8R"html(">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: circle(); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="0 1 17.796875 17">ab)html"
       u8R"html(</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="52.359375 41 17.796875 17)html"
       u8R"html(">ab</i><br><i rect="60 61 17.796875 17">ab</i><br><i rect="60 81 17.796875 17">)html"
       u8R"html(ab</i><br><i rect="172.35938 1 17.796875 17">ab</i><br><i rect="120 21 17.796875)html"
       u8R"html( 17">ab</i><br><i rect="120 41 17.796875 17">ab</i><br><i rect="120 61 17.796875)html"
       u8R"html( 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(120px 20p)html"
      u8R"html(x 0 0); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="0 1 17.796875 17">ab)html"
       u8R"html(</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.796875 17">ab</i><br>)html"
       u8R"html(<i rect="120 1 17.796875 17">ab</i><br><i rect="160 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="160 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i></div)html"
       u8R"html(>)html"});
  }

  TEST_CASE("BlockLayout: static positions in grids follow their alignment",
            "[Layout][BlockLayout][css-grid-2:static-position][css-position-3:resolving-insets]")
  {
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: center; justify-items: center )html"
      u8R"html(} .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: end; justify-items: end } .a {)html"
      u8R"html( position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: flex-end; justify-self: flex-en)html"
      u8R"html(d })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: flex-end; justify-items: flex-)html"
      u8R"html(end } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: self-end; justify-items: self-)html"
      u8R"html(end } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: self-start; justify-items: sel)html"
      u8R"html(f-start } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3p)html"
      u8R"html(x 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: stretch; justify-self: stretch )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: stretch; justify-items: stretc)html"
      u8R"html(h } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;)html"
      u8R"html(  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: baseline; justify-items: basel)html"
      u8R"html(ine } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: last baseline; justify-items: )html"
      u8R"html(last baseline } .a { position: absolute; width: 30px; height: 20px; margin: 1px )html"
      u8R"html(2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: normal; justify-items: normal )html"
      u8R"html(} .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: left })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; justify-self: left })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: right })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; justify-self: right })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-s)html"
      u8R"html(elf: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-s)html"
      u8R"html(elf: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; justify-self)html"
      u8R"html(: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify)html"
      u8R"html(-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justi)html"
      u8R"html(fy-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; ju)html"
      u8R"html(stify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal)html"
      u8R"html(; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center)html"
      u8R"html(; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; j)html"
      u8R"html(ustify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-e)html"
      u8R"html(nd; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-s)html"
      u8R"html(tart; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last b)html"
      u8R"html(aseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal)html"
      u8R"html(; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center)html"
      u8R"html(; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; j)html"
      u8R"html(ustify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-e)html"
      u8R"html(nd; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-s)html"
      u8R"html(tart; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last b)html"
      u8R"html(aseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: normal; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: self-end; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: self-start; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: last baseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal)html"
      u8R"html(; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center)html"
      u8R"html(; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; j)html"
      u8R"html(ustify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-e)html"
      u8R"html(nd; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-s)html"
      u8R"html(tart; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last b)html"
      u8R"html(aseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="-20 -18 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="-60 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="0 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="0 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: unsafe end; justify-self: unsafe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="-60 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; grid-template: 30px 1fr / 40px 1fr } .a { p)html"
      u8R"html(osition: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; grid-area)html"
      u8R"html(: 2 / 2; place-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; grid-template: 30px 1fr / 40px 1fr; place-c)html"
      u8R"html(ontent: end } .a { position: absolute; place-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="122.203125 82 17.796875 20">ab</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; place-self: cen)html"
      u8R"html(ter })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="62.65625 37 34.6875 40">ab<br>cd ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; place-self: center; left: 5px })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="9 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; place-self: center; bottom: 5px })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 179 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; place-self: center; margin: auto })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="65 47 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; place-self: str)html"
      u8R"html(etch })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 12 17.796875 20">ab</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; place-items: center } .a { position: absolu)html"
      u8R"html(te;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div rect="76 24)html"
       u8R"html(.5 8 20">x</div><div class=a rect="71.09375 47 17.796875 20">ab</div><div rect=")html"
       u8R"html(76 69.5 8 20">y</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; padding: 0; place-items: end } .a { positio)html"
      u8R"html(n: absolute; width: 50%; height: 50% })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 124 94"><div class=a rect)html"
       u8R"html(="-21 -1 150 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; display: inline-grid; place-items: center })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 0 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; display: grid-lanes; place-items: center; g)html"
      u8R"html(rid-template-columns: 1fr 1fr } .a { position: absolute; width: 30px; height: 20)html"
      u8R"html(px; margin: 1px 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; overflow: scroll; scrollbar-width: none; pl)html"
      u8R"html(ace-items: end } .a { position: absolute; width: 30px; height: 20px; margin: 1px)html"
      u8R"html( 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: static positions in flex containers stay where it's safe",
            "[Layout][BlockLayout][css-flexbox-1:abspos-items][css-position-3:resolving-insets]")
  {
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: center; justify-items: center )html"
      u8R"html(} .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: flex-end; justify-self: flex-en)html"
      u8R"html(d })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: flex-end; justify-items: flex-)html"
      u8R"html(end } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: left })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: right })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 -18 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: unsafe end; justify-self: unsafe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe cent)html"
      u8R"html(er } .a { position: absolute; width: 200px; height: 150px; align-self: safe cent)html"
      u8R"html(er; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe cent)html"
      u8R"html(er } .a { position: absolute; width: 200px; height: 150px; align-self: safe cent)html"
      u8R"html(er; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe center } .a { position: absolute; width: 200px; height: 150px; align-self: s)html"
      u8R"html(afe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe center } .a { position: absolute; width: 200px; height: 150px; align-self: s)html"
      u8R"html(afe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe center } .a { position: absolute; width: 200px; height: 150px; align-self: )html"
      u8R"html(safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe center } .a { position: absolute; width: 200px; height: 150px; align-self: )html"
      u8R"html(safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe end )html"
      u8R"html(} .a { position: absolute; width: 200px; height: 150px; align-self: safe end; ju)html"
      u8R"html(stify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="40 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe end )html"
      u8R"html(} .a { position: absolute; width: 200px; height: 150px; align-self: safe end; ju)html"
      u8R"html(stify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="40 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe end } .a { position: absolute; width: 200px; height: 150px; align-self: safe)html"
      u8R"html( end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe end } .a { position: absolute; width: 200px; height: 150px; align-self: safe)html"
      u8R"html( end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe end } .a { position: absolute; width: 200px; height: 150px; align-self: saf)html"
      u8R"html(e end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe end } .a { position: absolute; width: 200px; height: 150px; align-self: saf)html"
      u8R"html(e end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
  }
}
