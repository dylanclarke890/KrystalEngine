#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderMenuList.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListItem.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/MultiColumn/RenderMultiColumnSet.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderTextFragment.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableRow.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableSection.hpp"

#include <cmath>

namespace krys::web::layout::tests
{
  utf8_string BlockLayoutRectText(const LayoutRect &rect) noexcept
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

  LayoutRect BlockLayoutEnclosingRect(const LayoutRect &rect) noexcept
  {
    auto left = std::floor(rect.X().ToFloat());
    auto top = std::floor(rect.Y().ToFloat());
    auto right = std::ceil(rect.MaxX().ToFloat());
    auto bottom = std::ceil(rect.MaxY().ToFloat());
    return LayoutRect(LayoutUnit(left), LayoutUnit(top), LayoutUnit(right - left), LayoutUnit(bottom - top));
  }

  utf8_string BlockLayoutEnclosingRectText(const LayoutRect &rect) noexcept
  {
    return BlockLayoutRectText(BlockLayoutEnclosingRect(rect));
  }

  SizeF BlockLayoutTableFlipError(const RenderObject &renderer) noexcept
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

  LayoutRect BlockLayoutAbsoluteRect(const RenderObject &renderer, LayoutRect rect) noexcept
  {
    auto origin = renderer.LocalToAbsolute() + BlockLayoutTableFlipError(renderer);
    rect.Move(LayoutUnit(origin.X()), LayoutUnit(origin.Y()));
    return rect;
  }

  LayoutRect BlockLayoutAbsoluteLinesRect(const RenderObject &renderer, const auto &lines) noexcept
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

  bool ContainsBlockInInlineBox(const Box &box) noexcept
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
      return LayoutRect(fragment.BorderBoxRect.Width() - rect.MaxX(), rect.Y(), rect.Width(), rect.Height());
    };
    for (auto &[box, rect] : boundingBoxes)
    {
      // One with no width (an empty inline box) keeps none.
      auto isEmpty = !rect.Width();
      rect = flipsHorizontally ? flip(BlockLayoutEnclosingRect(flip(rect))) : BlockLayoutEnclosingRect(rect);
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
        CHECK(BlockLayoutEnclosingRectText(rect)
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

  List<LayoutRect> RenderTreeColumnRects(const RenderMultiColumnFlow &flow, const LayoutRect &rect) noexcept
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

  void CheckMulticolMatchesRenderTree(const BoxFragment &fragment, const RenderBox &multicol,
                                      const BoxTree &tree) noexcept
  {
    const auto *flow = Downcast<RenderBlockFlow>(multicol).MultiColumnFlow();
    REQUIRE(flow);
    CHECK(fragment.RareData().ColumnWidth == flow->ColumnWidth());
    const auto *set = flow->FirstMultiColumnSet();
    for (const auto &columnSet : fragment.RareData().ColumnSets)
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

  const BoxFragment *FindBlockLayoutFragment(const BoxFragment &fragment, const BoxTree &tree,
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

  void CheckForeignContentMatchesRenderTree(const SVGFragment &svg, const AffineTransform &transform,
                                            const BoxTree &tree) noexcept
  {
    for (const auto &child : svg.Children)
    {
      auto childTransform = transform * child.Transform;
      if (child.ForeignContent && childTransform.IsIdentityOrTranslation())
      {
        CheckFragmentsMatchRenderTree(*child.ForeignContent,
                                      LayoutPoint(childTransform.MapPoint(child.Viewport.Location())), tree);
      }
      CheckForeignContentMatchesRenderTree(child, childTransform, tree);
    }
  }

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
        auto *firstLetter = textFragment ? DynamicDowncast<RenderBox>(textFragment->FirstLetter()) : nullptr;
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
            CHECK(
              BlockLayoutEnclosingRectText(textRect)
              == BlockLayoutEnclosingRectText(BlockLayoutAbsoluteLinesRect(*text, text->LinesBoundingBox())));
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
        if (!child.RareData().ColumnSets.empty())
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
      if (child.RareData().Math && child.RareData().Math->Drawing.HidesContent)
      {
        continue;
      }
      CheckFragmentsMatchRenderTree(child, borderBox.Location(), tree);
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

  utf8_string BlockLayoutCellSizes(utf8_string markup) noexcept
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

  utf8_string WithDoctype(utf8_string markup, utf8_stringview doctype)
  {
    auto noQuirks = utf8_stringview {u8"<!DOCTYPE html>"};
    krys_assert(markup.starts_with(noQuirks));
    return utf8_string(doctype) + markup.substr(noQuirks.size());
  }

  void CheckBlockLayoutMatchesRenderTree(utf8_string markup) noexcept
  {
    ResolverFixture fixture {krys::move(markup)};
    CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
  }

  utf8_string BlockLayoutScene(utf8_stringview style, utf8_stringview body, utf8_stringview doctype)
  {
    return WithDoctype(AhemDocument(utf8_string(style), utf8_string(body)), doctype);
  }

  void CheckBlockLayoutScenes(utf8_stringview style, std::initializer_list<utf8_stringview> bodies,
                              utf8_stringview doctype)
  {
    for (auto body : bodies)
    {
      CAPTURE(utf8_string(body));
      CheckBlockLayoutMatchesRenderTree(BlockLayoutScene(style, body, doctype));
    }
  }

  List<std::pair<RefPtr<Element>, utf8_string>> BlockLayoutElementRects(Document &document)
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

  void CheckBlockLayoutRects(utf8_stringview style, std::initializer_list<utf8_stringview> bodies,
                             utf8_stringview doctype)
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
}
