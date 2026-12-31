#include "Krystal.Web/CSS/Conditional/ContainerSizeTracker.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerBox.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"

namespace krys::web::css
{
  ContainerSizeTracker::ContainerSizeTracker() noexcept = default;

  ContainerSizeTracker::~ContainerSizeTracker() noexcept = default;

  bool ContainerSizeTracker::InvalidateResizedContainers(const Document &document,
                                                         HashSet<const Element *> &invalidated) noexcept
  {
    auto previousSizes = krys::move(_sizes);
    _sizes.clear();
    List<Element *> resized;
    for (const auto &item : document.QueryContainers())
    {
      const auto box = ContainerBoxOf(*item);
      if (!box)
      {
        continue;
      }
      // A ::before or ::after container restyles through its host, as invalidation works on elements.
      auto *container = item.get();
      if (auto *pseudoElement = DynamicDowncast<PseudoElement>(container))
      {
        container = pseudoElement->HostElement();
      }
      if (!container)
      {
        continue;
      }

      // Only the axes the container type makes queryable count.
      const auto size = box->ContentSize;
      auto queriedSizeChanged = [&](LayoutSize previous)
      {
        switch (box->Style->ContainerType())
        {
          case computed::ContainerType::InlineSize:
            return box->Style->GetWritingMode().IsHorizontal() ? size.Width() != previous.Width()
                                                               : size.Height() != previous.Height();
          case computed::ContainerType::Size:   return size != previous;
          case computed::ContainerType::Normal: break;
        }
        krys_unreachable();
      };
      auto previous = previousSizes.find(container);
      bool changed = previous == previousSizes.end() || !previous->second.first
                     || queriedSizeChanged(previous->second.second);
      if (changed && invalidated.insert(container).second)
      {
        resized.push_back(container);
      }
      _sizes.insert_or_assign(
        container, Pair<WeakPtr<const Element>, LayoutSize> {CreateWeakPtr<const Element>(container), size});
    }

    for (auto *container : resized)
    {
      container->InvalidateForQueryContainerSizeChange();
    }
    return !resized.empty();
  }
}
