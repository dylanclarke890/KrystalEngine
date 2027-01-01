#include "Krystal.Web/Page/ChangedArea.hpp"
#include "Krystal.Web/DOM/Nodes/Node.hpp"
#include <algorithm>

namespace krys::web
{
  void ChangedArea::AddIn(const RectI &rect, Node *owner) noexcept
  {
    // What's in a box of no size, or what its layer does, may show all the same.
    if (_isAll || (rect.IsEmpty() && !owner))
    {
      return;
    }
    _region.Unite(krys::Region(rect));
    const auto [it, isNew] = _partOf.try_emplace(owner, _parts.size());
    if (!isNew && _parts[it->second].Owner.get() == owner)
    {
      _parts[it->second].Region.Unite(krys::Region(rect));
      return;
    }
    it->second = _parts.size();
    auto &part = _parts.emplace_back();
    part.HasOwner = owner != nullptr;
    part.Region = krys::Region(rect);
    if (owner)
    {
      part.Owner = CreateWeakPtr<Node>(owner);
    }
  }

  void ChangedArea::AddMoved(const SizeI &by) noexcept
  {
    const auto addMoved = [&](krys::Region &region)
    {
      auto moved = region;
      moved.Translate(by);
      region.Unite(moved);
    };
    addMoved(_region);
    addMoved(_anywhere);
    for (auto &part : _parts)
    {
      addMoved(part.Region);
    }
  }

  void ChangedArea::AddScrolled(Node &scroller) noexcept
  {
    if (!_isAll
        && std::ranges::none_of(_scrolled,
                                [&](const WeakPtr<Node> &other) { return other.get() == &scroller; }))
    {
      _scrolled.push_back(CreateWeakPtr<Node>(&scroller));
    }
  }

  void ChangedArea::AddRepaintedLayer(Node *owner) noexcept
  {
    if (_isAll)
    {
      return;
    }
    if (!owner)
    {
      _repaintsUnlayered = true;
      return;
    }
    const auto [it, isNew] = _repaintedLayerOf.try_emplace(owner, _repaintedLayers.size());
    if (!isNew && _repaintedLayers[it->second].get() == owner)
    {
      return;
    }
    it->second = _repaintedLayers.size();
    AddLayer(*owner);
    _repaintedLayers.push_back(CreateWeakPtr<Node>(owner));
  }

  void ChangedArea::AddLayer(Node &owner) noexcept
  {
    if (!_isAll)
    {
      _changedLayers.push_back(CreateWeakPtr<Node>(&owner));
    }
  }
}
