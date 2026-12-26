#include "Krystal.Web/CSS/AnchorPosition/AnchorPositioningTracker.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionFallbackSelection.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD AnchorPositionedKey KeyFor(const Styleable &styleable) noexcept
    {
      return {ShareRefPtr<const Element>(&styleable.Element), styleable.PseudoElementIdentifier};
    }
  }

  AnchorPositioningTracker::AnchorPositioningTracker() noexcept = default;

  AnchorPositioningTracker::~AnchorPositioningTracker() noexcept = default;

  bool AnchorPositioningTracker::InvalidateForMovedAnchors(RenderView &renderView,
                                                           HashSet<const Element *> &invalidated) noexcept
  {
    auto previousPositions = krys::move(_anchorPositions);
    _anchorPositions.clear();
    if (renderView.Anchors().empty())
    {
      return false;
    }

    // Anchor functions can resolve against any side of any containing block that can hold absolutely
    // positioned boxes, so their sizes count as the anchor's position too.
    auto positionOf = [](const RenderBoxModelObject &anchor)
    {
      AnchorPosition position {.AbsoluteRect =
                                 LayoutRect(anchor.AbsoluteBoundingBoxRectIgnoringTransforms())};
      for (auto *containingBlock = anchor.ContainingBlock(); containingBlock;
           containingBlock = containingBlock->ContainingBlock())
      {
        if (containingBlock->CanContainAbsolutelyPositionedObjects())
        {
          position.ContainingBlockSizes.push_back(containingBlock->ContentBoxSize());
        }
      }
      return position;
    };

    auto anchoredByAnchor = MakeAnchorPositionedForAnchorMap(_anchorPositionedToAnchorMap);
    List<Ref<Element>> toInvalidate;
    for (const auto *anchor : renderView.Anchors())
    {
      auto position = positionOf(*anchor);
      auto previous = previousPositions.find(anchor);
      bool moved =
        previous == previousPositions.end() || !previous->second.first || previous->second.second != position;
      _anchorPositions.insert_or_assign(
        anchor, Pair<WeakPtr<const RenderObject>, AnchorPosition> {CreateWeakPtr<const RenderObject>(anchor),
                                                                   krys::move(position)});
      auto anchored = moved ? anchoredByAnchor.find(anchor) : anchoredByAnchor.end();
      if (anchored == anchoredByAnchor.end())
      {
        continue;
      }
      for (auto &element : anchored->second)
      {
        if (invalidated.insert(element.get()).second)
        {
          toInvalidate.push_back(element);
        }
      }
    }

    for (auto &element : toInvalidate)
    {
      // Boxes positioned at layout time need laying out again; the rest need restyling.
      auto *renderer = element->Renderer();
      if (renderer && IsLayoutTimeAnchorPositioned(renderer->Style()))
      {
        element->MarkForLayout(dom::LayoutMark::NeedsLayout);
        renderer->SetNeedsLayout();
      }
      element->InvalidateForAnchorRectChange();
    }
    return !toInvalidate.empty();
  }

  bool AnchorPositioningTracker::InvalidateForOverflowingBoxes(RenderView &renderView,
                                                               HashSet<const Element *> &invalidated) noexcept
  {
    bool didInvalidate = false;
    for (const auto *box : renderView.PositionTryBoxes())
    {
      if (!OverflowsInsetModifiedContainingBlock(*box))
      {
        continue;
      }
      auto *element = box->GetElement();
      if (auto *pseudoElement = DynamicDowncast<PseudoElement>(element))
      {
        element = pseudoElement->HostElement();
      }
      if (element && invalidated.insert(element).second)
      {
        element->InvalidateForAnchorRectChange();
        didInvalidate = true;
      }
    }
    return didInvalidate;
  }

  void AnchorPositioningTracker::DidResolveStyle(RenderView *renderView) noexcept
  {
    if (renderView)
    {
      UpdateScrollAdjustments(*renderView);
    }
    std::erase_if(_anchorPositionedToAnchorMap, [](const auto &elementAndEntry)
                  { return !elementAndEntry.second.Element || elementAndEntry.second.Anchors.empty(); });
  }

  Maybe<size_t>
    AnchorPositioningTracker::LastSuccessfulPositionOptionIndexFor(const Styleable &styleable) const noexcept
  {
    auto it = _lastSuccessfulPositionOptionIndexes.find(KeyFor(styleable));
    if (it == _lastSuccessfulPositionOptionIndexes.end())
    {
      return null;
    }
    return it->second;
  }

  void AnchorPositioningTracker::SetLastSuccessfulPositionOptionIndexes(
    HashMap<AnchorPositionedKey, size_t, AnchorPositionedKeyHash> indexes) noexcept
  {
    _lastSuccessfulPositionOptionIndexes = krys::move(indexes);
  }

  void AnchorPositioningTracker::ForgetLastSuccessfulPositionOptionIndex(const Styleable &styleable) noexcept
  {
    _lastSuccessfulPositionOptionIndexes.erase(KeyFor(styleable));
  }
}
