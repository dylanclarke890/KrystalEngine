#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    template <typename TFunction>
    void ForEachScrollContainer(const layout::BoxFragment &fragment, const TFunction &function) noexcept;

    /// @brief Does it for those in the `<foreignObject>`s in @p svg.
    template <typename TFunction>
    void ForEachScrollContainerInSVG(const layout::SVGFragment &svg, const TFunction &function) noexcept
    {
      if (svg.ForeignContent)
      {
        ForEachScrollContainer(*svg.ForeignContent, function);
      }
      for (const auto &child : svg.Children)
      {
        ForEachScrollContainerInSVG(child, function);
      }
    }

    template <typename TFunction>
    void ForEachScrollContainer(const layout::BoxFragment &fragment, const TFunction &function) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (child.GeneratingBox->IsScrollContainer())
        {
          function(*child.GeneratingBox);
        }
        if (child.SVG)
        {
          ForEachScrollContainerInSVG(child.SVG->Content, function);
        }
        ForEachScrollContainer(child, function);
      }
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
  {
    ForEachScrollContainer(root,
                           [&](const layout::Box &box)
                           {
                             const auto *element = tree.GeneratingElement(box);
                             // One that columns break has a fragment in each.
                             if (!element || _indices.contains(element))
                             {
                               return;
                             }
                             auto client = painting::ClientBoxOf(placement, *element);
                             auto area = painting::ScrollAreaOf(placement, *element);
                             if (!client || !area)
                             {
                               return;
                             }
                             _indices.insert_or_assign(element, _nodes.size());
                             _nodes.push_back({.Container = &box,
                                               .ScrolledElement = element,
                                               .Parent = null,
                                               .VisibleSize = RoundedAreaSize(*client),
                                               .ContentsSize = RoundedAreaSize(*area),
                                               .Origin = PointI(RoundToInt(client->X() - area->X()),
                                                                RoundToInt(client->Y() - area->Y()))});
                           });
    for (auto &node : _nodes)
    {
      // By containing blocks: an absolutely positioned box doesn't move with what's between it and its own.
      const auto *box = node.Container;
      while (!Is<layout::InitialContainingBlock>(*box) && !node.Parent)
      {
        box = box->IsOutOfFlowPositioned() ? &box->OutOfFlowContainingBlock() : &box->Parent();
        const auto *element = box->IsScrollContainer() ? tree.GeneratingElement(*box) : nullptr;
        if (auto index = element ? _indices.find(element) : _indices.end(); index != _indices.end())
        {
          node.Parent = index->second;
        }
      }
    }
  }

  const ScrollNode *ScrollTree::NodeOf(const Element &element) const noexcept
  {
    auto index = _indices.find(&element);
    return index == _indices.end() ? nullptr : &_nodes[index->second];
  }
}
