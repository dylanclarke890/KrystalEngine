#include "Krystal.Web/CSS/AnchorPosition/AnchorPositioningTracker.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionFallbackSelection.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <utility>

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

  void AnchorPositioningTracker::NoteAnchorPlaces(const Element &anchored) noexcept
  {
    const auto it = _anchorPositionedToAnchorMap.find(&anchored);
    if (it == _anchorPositionedToAnchorMap.end())
    {
      return;
    }
    for (const auto &anchor : it->second.Anchors)
    {
      const auto *element = anchor.Element.get();
      const auto known = element ? _anchorPlaces.find(element) : _anchorPlaces.end();
      if (!element || (known != _anchorPlaces.end() && known->second.first))
      {
        continue;
      }
      if (auto place = AnchorPlaceOf(*element))
      {
        _anchorPlaces.insert_or_assign(
          element, Pair<WeakPtr<const Element>, AnchorPlace> {CreateWeakPtr(element), krys::move(*place)});
      }
    }
  }

  bool AnchorPositioningTracker::InvalidateAnchored(const Document &document,
                                                    HashSet<const Element *> &invalidated) noexcept
  {
    const auto previous = std::exchange(_anchorPlaces, {});
    List<Ref<Element>> toInvalidate;
    const auto invalidate = [&](Element &element)
    {
      if (invalidated.insert(&element).second)
      {
        toInvalidate.push_back(ShareRef(element));
      }
    };
    HashSet<const Element *> moved;
    for (const auto &[address, entry] : _anchorPositionedToAnchorMap)
    {
      auto *anchored = entry.Element.get();
      for (const auto &anchor : entry.Anchors)
      {
        const auto *element = anchor.Element.get();
        if (!anchored || !element)
        {
          continue;
        }
        if (!_anchorPlaces.contains(element))
        {
          auto place = AnchorPlaceOf(*element);
          const auto was = previous.find(element);
          if (!place || was == previous.end() || !was->second.first || was->second.second != *place)
          {
            moved.insert(element);
          }
          _anchorPlaces.emplace(
            element, Pair<WeakPtr<const Element>, AnchorPlace> {CreateWeakPtr(element),
                                                                krys::move(place).value_or(AnchorPlace {})});
        }
        if (moved.contains(element))
        {
          invalidate(*anchored);
        }
      }
    }
    for (const auto &element : document.PositionTryElements())
    {
      if (OverflowsItsArea(*element))
      {
        auto *pseudoElement = DynamicDowncast<PseudoElement>(*element);
        if (auto *host = pseudoElement ? pseudoElement->HostElement() : element.get())
        {
          invalidate(*host);
        }
      }
    }
    for (const auto &element : toInvalidate)
    {
      if (const auto *style = element->BoxStyle(); style && IsLayoutTimeAnchorPositioned(*style))
      {
        element->MarkForLayout(dom::LayoutMark::NeedsLayout);
      }
      element->InvalidateForAnchorRectChange();
    }
    return !toInvalidate.empty();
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
