#include "Krystal.Web/Painting/Placement/ListBoxRows.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptGroupElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include <algorithm>

namespace krys::web::painting
{
  ListBoxRows::ListBoxRows(const HTMLSelectElement &select, const LayoutRect &contentBox,
                           const LayoutRect &clientBox, LayoutUnit rowHeight) noexcept
      : _select(select), _contentBox(contentBox), _clientBox(clientBox), _rowHeight(rowHeight),
        _scrolled(select.BoxScrollPosition().Y())
  {
  }

  Maybe<ListBoxRows> ListBoxRows::Of(const FragmentPlacement &placement,
                                     const HTMLSelectElement &select) noexcept
  {
    const auto *fragment = layout::ListBoxOf(&select) ? BoxFragmentOf(placement, select) : nullptr;
    auto client = fragment ? ClientBoxOf(placement, select) : null;
    if (!client)
    {
      return null;
    }
    return ListBoxRows(select, fragment->ContentBoxRect, *client,
                       layout::ListBoxRowHeight(fragment->GeneratingBox->Style()));
  }

  int32 ListBoxRows::Count() const noexcept
  {
    return static_cast<int32>(_select.ListItems().size());
  }

  LayoutRect ListBoxRows::RectOf(int32 index) const noexcept
  {
    return {_contentBox.X(), _contentBox.Y() + _rowHeight * index - LayoutUnit(_scrolled),
            _contentBox.Width(), _rowHeight};
  }

  Maybe<LayoutRect> ListBoxRows::RectOf(const Element &item) const noexcept
  {
    const auto &items = _select.ListItems();
    auto first = std::ranges::find_if(items, [&](const auto &listed) { return listed.get() == &item; });
    if (first == items.end())
    {
      return null;
    }
    auto rect = RectOf(static_cast<int32>(first - items.begin()));
    if (Is<HTMLOptGroupElement>(**first))
    {
      auto end = std::find_if(first + 1, items.end(),
                              [&](const auto &listed) { return listed->ParentNode() != &item; });
      rect.SetHeight(_rowHeight * static_cast<int32>(end - first));
    }
    return rect;
  }

  int32 ListBoxRows::IndexAt(LayoutPoint point) const noexcept
  {
    if (point.X() < _contentBox.X() || point.X() >= _contentBox.MaxX() || point.Y() < _clientBox.Y()
        || point.Y() >= _clientBox.MaxY())
    {
      return -1;
    }
    auto index = ((point.Y() - _contentBox.Y() + LayoutUnit(_scrolled)) / _rowHeight).Floor();
    return index >= 0 && index < Count() ? index : -1;
  }

  int32 ListBoxRows::FirstInView(int32 scrolled) const noexcept
  {
    return (LayoutUnit(scrolled) / _rowHeight).Ceil();
  }

  int32 ListBoxRows::EndInView() const noexcept
  {
    // The last has no space after it.
    auto end = LayoutUnit(_scrolled) + _contentBox.Height() + LayoutUnit(layout::ListBoxRowSpacing);
    return std::min(Count(), (end / _rowHeight).Floor());
  }

  int32 ListBoxRows::CountInView() const noexcept
  {
    return std::max(1, ((_contentBox.Height() + LayoutUnit(layout::ListBoxRowSpacing)) / _rowHeight).ToInt());
  }

  Maybe<int32> ListBoxRows::PositionRevealing(int32 index, int32 scrolled) const noexcept
  {
    if (index < 0 || index >= Count())
    {
      return null;
    }
    // What shows in the padding is in view too.
    auto start = _rowHeight * index;
    auto end = start + _rowHeight - LayoutUnit(layout::ListBoxRowSpacing);
    auto viewStart = LayoutUnit(scrolled) - (_contentBox.Y() - _clientBox.Y());
    auto viewEnd = LayoutUnit(scrolled) + (_clientBox.MaxY() - _contentBox.Y());
    if (start >= viewStart && end <= viewEnd)
    {
      return null;
    }
    return (index < FirstInView(scrolled) ? start : end - _contentBox.Height()).Ceil();
  }
}
