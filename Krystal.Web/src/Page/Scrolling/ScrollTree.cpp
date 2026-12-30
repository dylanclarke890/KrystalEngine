#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    template <typename TFunction>
    void ForEachBox(const layout::BoxFragment &fragment, const TFunction &function) noexcept;

    /// @brief Does it for the boxes in the `<foreignObject>`s in @p svg.
    template <typename TFunction>
    void ForEachBoxInSVG(const layout::SVGFragment &svg, const TFunction &function) noexcept
    {
      if (svg.ForeignContent)
      {
        ForEachBox(*svg.ForeignContent, function);
      }
      for (const auto &child : svg.Children)
      {
        ForEachBoxInSVG(child, function);
      }
    }

    template <typename TFunction>
    void ForEachBox(const layout::BoxFragment &fragment, const TFunction &function) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        function(*child.GeneratingBox);
        if (child.SVG)
        {
          ForEachBoxInSVG(child.SVG->Content, function);
        }
        ForEachBox(child, function);
      }
    }

    /// @brief Whether @p box is in something fixed, whose containing block is the viewport.
    KRYS_NODISCARD bool IsFixedToViewport(const layout::Box &box) noexcept
    {
      const auto *around = &box;
      while (!Is<layout::InitialContainingBlock>(*around))
      {
        auto isFixed = around->IsFixedPositioned();
        around = around->IsOutOfFlowPositioned() ? &around->OutOfFlowContainingBlock() : &around->Parent();
        if (isFixed && Is<layout::InitialContainingBlock>(*around))
        {
          return true;
        }
      }
      return false;
    }

    KRYS_NODISCARD uint64 NextScrollTreeId() noexcept
    {
      static uint64 last = 0;
      return ++last;
    }

    /// @brief The size of @p area in whole pixels.
    KRYS_NODISCARD SizeI RoundedAreaSize(const LayoutRect &area) noexcept
    {
      return SizeI(RoundToInt(area.Width()), RoundToInt(area.Height()));
    }
  }

  ScrollPosition ScrollNode::MinimumPosition() const noexcept
  {
    return ScrollPosition(-Origin.X(), -Origin.Y());
  }

  ScrollPosition ScrollNode::MaximumPosition() const noexcept
  {
    return ScrollPosition(std::max(0, ContentsSize.Width() - VisibleSize.Width()) - Origin.X(),
                          std::max(0, ContentsSize.Height() - VisibleSize.Height()) - Origin.Y());
  }

  ScrollTree::ScrollTree(const layout::BoxTree &tree, const layout::BoxFragment &root,
                         const painting::FragmentPlacement &placement) noexcept
      : _id(0)
  {
    FindAgain(tree, root, placement);
  }

  void ScrollTree::FindAgain(const layout::BoxTree &tree, const layout::BoxFragment &root,
                             const painting::FragmentPlacement &placement) noexcept
  {
    _id = NextScrollTreeId();
    _nodes.clear();
    _indices.clear();
    _byContainer.clear();
    _viewportSnapElements.clear();
    SmallList<const layout::Box *, 8> snapBoxes;
    auto takeBox = [&](const layout::Box &box)
    {
      auto *element = tree.GeneratingElement(box);
      if (element && !box.Style().ScrollSnapAlign().IsNone())
      {
        snapBoxes.push_back(&box);
      }
      // One that columns break has a fragment in each.
      const auto *listBox = layout::ListBoxOf(element);
      if (!element || !(box.IsScrollContainer() || listBox) || _indices.contains(element))
      {
        return;
      }
      auto client = painting::ClientBoxOf(placement, *element);
      auto area = painting::ScrollAreaOf(placement, *element);
      if (!client || !area)
      {
        return;
      }
      auto visible = RoundedAreaSize(*client);
      auto contents = RoundedAreaSize(*area);
      if (listBox)
      {
        // It scrolls its rows through its content box.
        auto rows = layout::ListBoxContentHeight(*listBox, box.Style());
        auto hidden =
          std::max(0, (rows - painting::BoxFragmentOf(placement, *element)->ContentBoxRect.Height()).Ceil());
        contents.SetHeight(std::max(0, rows.ToInt()));
        visible.SetHeight(contents.Height() - hidden);
      }
      _indices.insert_or_assign(element, _nodes.size());
      _byContainer.insert_or_assign(&box, _nodes.size());
      _nodes.push_back(
        {.Container = &box,
         .ScrolledElement = element,
         .Parent = null,
         .VisibleSize = visible,
         .ContentsSize = contents,
         .Origin = PointI(RoundToInt(client->X() - area->X()), RoundToInt(client->Y() - area->Y())),
         .SnapElements = {}});
    };
    ForEachBox(root, takeBox);
    for (auto &node : _nodes)
    {
      node.Parent = IndexAround(*node.Container);
    }
    for (const auto *box : snapBoxes)
    {
      auto *element = tree.GeneratingElement(*box);
      auto index = IndexAround(*box);
      // What's fixed to the viewport doesn't move with it.
      if (!index && IsFixedToViewport(*box))
      {
        continue;
      }
      auto &elements = index ? _nodes[*index].SnapElements : _viewportSnapElements;
      if (!std::ranges::contains(elements, element))
      {
        elements.push_back(element);
      }
    }
  }

  Maybe<size_t> ScrollTree::IndexAround(const layout::Box &box) const noexcept
  {
    const auto *around = &box;
    while (!Is<layout::InitialContainingBlock>(*around))
    {
      around = around->IsOutOfFlowPositioned() ? &around->OutOfFlowContainingBlock() : &around->Parent();
      if (auto index = _byContainer.find(around); index != _byContainer.end())
      {
        return index->second;
      }
    }
    return null;
  }

  List<Element *> ScrollTree::ElementsFrom(Maybe<size_t> index) const noexcept
  {
    List<Element *> elements;
    for (; index; index = _nodes[*index].Parent)
    {
      elements.push_back(_nodes[*index].ScrolledElement);
    }
    return elements;
  }

  List<Element *> ScrollTree::ElementsFrom(const Element &element) const noexcept
  {
    auto index = _indices.find(&element);
    return ElementsFrom(index == _indices.end() ? null : Maybe<size_t>(index->second));
  }

  bool ScrollTree::IsApartFrom(const Element &element) const noexcept
  {
    const auto isIn = [](const Node *node, const Element &around)
    {
      while (node && node != &around)
      {
        node = node->ParentInComposedTree();
      }
      return node != nullptr;
    };
    const auto areApart = [&](const Element *other)
    {
      return !isIn(other, element) && !isIn(&element, *other);
    };
    return std::ranges::all_of(_viewportSnapElements, areApart)
           && std::ranges::all_of(_nodes,
                                  [&](const ScrollNode &node) { return areApart(node.ScrolledElement); });
  }

  const ScrollNode *ScrollTree::NodeOf(const Element &element) const noexcept
  {
    auto index = _indices.find(&element);
    return index == _indices.end() ? nullptr : &_nodes[index->second];
  }
}
