#pragma once

#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::boo::tests
{
  inline void CollectFragmentScrollStates(const web::layout::SVGFragment &svg,
                                          const web::layout::BoxTree &tree,
                                          web::painting::FragmentScrollStates &states);

  /// @brief Gathers how far the render tree has scrolled the scroll containers under @p fragment, for the
  /// fragment tree to paint them as far.
  inline void CollectFragmentScrollStates(const web::layout::BoxFragment &fragment,
                                          const web::layout::BoxTree &tree,
                                          web::painting::FragmentScrollStates &states)
  {
    for (const auto &child : fragment.Children)
    {
      const auto *element = tree.GeneratingElement(*child.GeneratingBox);
      const auto *renderer = element ? DynamicDowncast<web::RenderBox>(element->Renderer()) : nullptr;
      const auto *layer = renderer && renderer->HasLayer() ? renderer->Layer() : nullptr;
      // A list box scrolls itself.
      const web::ScrollableArea *area = layer ? layer->GetScrollableArea() : nullptr;
      if (const auto *listBox = renderer ? DynamicDowncast<web::RenderListBox>(*renderer) : nullptr)
      {
        area = listBox;
      }
      if (area)
      {
        // Overlay scrollbars fade together.
        const auto *scrollbar =
          area->VerticalScrollbar() ? area->VerticalScrollbar() : area->HorizontalScrollbar();
        auto opacity = scrollbar && scrollbar->IsOverlayScrollbar() ? scrollbar->Opacity() : 1.f;
        if (area->GetScrollPosition() != web::ScrollPosition {} || opacity != 1.f)
        {
          states.insert_or_assign(child.GeneratingBox.get(),
                                  web::painting::FragmentScrollState {area->GetScrollPosition(), opacity});
        }
      }
      if (child.SVG)
      {
        CollectFragmentScrollStates(child.SVG->Content, tree, states);
      }
      CollectFragmentScrollStates(child, tree, states);
    }
  }

  /// @brief Does the same with the scroll containers in the `<foreignObject>`s in @p svg.
  inline void CollectFragmentScrollStates(const web::layout::SVGFragment &svg,
                                          const web::layout::BoxTree &tree,
                                          web::painting::FragmentScrollStates &states)
  {
    if (svg.ForeignContent)
    {
      CollectFragmentScrollStates(*svg.ForeignContent, tree, states);
    }
    for (const auto &child : svg.Children)
    {
      CollectFragmentScrollStates(child, tree, states);
    }
  }

  /// @brief Paints the page @p view shows, @p width by @p height, with the fragment tree and with the render
  /// tree.
  KRYS_NODISCARD inline Pair<GoldenImage, GoldenImage> PaintWithBothTrees(RepaintFixture &fixture, View &view,
                                                                          uint32 width, uint32 height)
  {
    auto expected = fixture.Repainted(view);

    auto tree = web::layout::BoxTree::Build(view.Document());
    auto fragments =
      web::layout::LayoutBoxTree(tree, web::LayoutSize(web::LayoutUnit(static_cast<int32>(width)),
                                                       web::LayoutUnit(static_cast<int32>(height))));
    web::DisplayListRecorder recorder(SizeF(static_cast<float>(width), static_cast<float>(height)));
    // The view shows its base background behind the canvas.
    recorder.FillRect(RectF(0, 0, static_cast<float>(width), static_cast<float>(height)),
                      view.Document().View()->BaseBackgroundColor());
    web::painting::FragmentScrollStates scrollStates;
    CollectFragmentScrollStates(fragments, tree, scrollStates);
    // The viewport's, the frame view's.
    const auto &frameView = *view.Document().View();
    const auto *viewportScrollbar =
      frameView.VerticalScrollbar() ? frameView.VerticalScrollbar() : frameView.HorizontalScrollbar();
    scrollStates.insert_or_assign(
      fragments.GeneratingBox.get(),
      web::painting::FragmentScrollState {
        frameView.GetScrollPosition(),
        viewportScrollbar && viewportScrollbar->IsOverlayScrollbar() ? viewportScrollbar->Opacity() : 1.f});
    web::painting::PaintFragmentTree(tree, fragments, recorder, scrollStates);
    return {fixture.Replayed(view, *recorder.TakeDisplayList()), krys::move(expected)};
  }
}
