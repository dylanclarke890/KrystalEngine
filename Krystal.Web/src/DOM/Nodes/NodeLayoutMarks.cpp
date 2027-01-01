#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/ContainerNode.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Node.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  void Node::MarkForLayout(dom::LayoutMark mark) noexcept
  {
    if (auto *pseudoElement = DynamicDowncast<PseudoElement>(*this))
    {
      if (auto *host = pseudoElement->HostElement())
      {
        host->MarkForLayout(dom::LayoutMark::NeedsBoxes);
      }
      return;
    }
    // What's marked shows in the next frame.
    if (!_layoutMarks.contains(mark) && NodeDocument().GetSettings().UsesBoxLayout)
    {
      NodeDocument().ScheduleRenderingUpdate({});
    }
    _layoutMarks.Add(mark);
    if (auto *view = mark == dom::LayoutMark::NeedsRepaint ? nullptr : NodeDocument().View())
    {
      view->LayoutContext().SetNeedsBoxLayout();
    }
    // All the way up: one that's marked may have been moved since, under others that aren't.
    for (auto *ancestor = ParentInComposedTree(); ancestor; ancestor = ancestor->ParentInComposedTree())
    {
      ancestor->_layoutMarks.Add(dom::LayoutMark::DescendantChanged);
    }
  }

  void Node::ReportLayoutChange(dom::LayoutMark mark) noexcept
  {
    MarkForLayout(mark);
    if (auto *renderer = Renderer())
    {
      if (mark == dom::LayoutMark::NeedsRepaint)
      {
        renderer->Repaint();
      }
      else
      {
        renderer->SetNeedsLayoutAndPreferredWidthsUpdate();
      }
    }
    if (auto *view = mark == dom::LayoutMark::NeedsRepaint ? nullptr : NodeDocument().View())
    {
      view->LayoutContext().ScheduleLayout();
    }
  }

  void Node::ClearLayoutMarks() noexcept
  {
    auto marks = std::exchange(_layoutMarks, {});
    // What's under a node that needs boxes is marked however it got there.
    if (!marks.contains(dom::LayoutMark::DescendantChanged) && !marks.contains(dom::LayoutMark::NeedsBoxes))
    {
      return;
    }
    if (auto *element = DynamicDowncast<Element>(*this))
    {
      if (auto *shadowRoot = dom::TreeTraversal::GetShadowRoot(*element))
      {
        shadowRoot->ClearLayoutMarks();
      }
    }
    if (auto *container = DynamicDowncast<ContainerNode>(*this))
    {
      for (auto *child = container->FirstChild(); child; child = child->NextSibling())
      {
        child->ClearLayoutMarks();
      }
    }
  }
}
