#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include <algorithm>
#include <cstddef>

namespace krys
{
  /// @brief A set of objects held weakly, in the order they were added: one that has gone is left out as it's
  /// read, and dropped as the set grows.
  template <typename T>
  class WeakSet final
  {
    /// How many items are looked through one by one, rather than by where they are.
    constexpr static size_t MaxUnindexedItems = 16;

  private:
    // Some may have gone, or been removed.
    List<WeakPtr<T>> _items;
    // Where each object is in the list, once there are many. One that has gone may still be in it, and
    // another have its address since.
    UniquePtr<HashMap<const T *, uint32>> _places;
    // How many items there are when those that have gone are next dropped.
    size_t _maxItems {MaxUnindexedItems};

  public:
    /// @brief Adds @p item, unless it's in the set already.
    void Add(T &item) noexcept
    {
      if (Contains(item))
      {
        return;
      }
      if (_items.size() >= _maxItems)
      {
        DropMissing();
      }
      if (_places)
      {
        _places->insert_or_assign(&item, static_cast<uint32>(_items.size()));
      }
      _items.push_back(CreateWeakPtr(&item));
    }

    void Remove(T &item) noexcept
    {
      const auto place = PlaceOf(item);
      if (place == _items.size())
      {
        return;
      }
      if (_places)
      {
        _places->erase(&item);
        _items[place] = nullptr;
      }
      else
      {
        _items.erase(_items.begin() + static_cast<std::ptrdiff_t>(place));
      }
    }

    KRYS_NODISCARD bool Contains(const T &item) const noexcept
    {
      return PlaceOf(item) != _items.size();
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return std::ranges::none_of(_items, [](const WeakPtr<T> &entry) { return !!entry; });
    }

    /// @brief The objects in the set that are still alive, in the order they were added.
    KRYS_NODISCARD List<Ref<T>> Items() const noexcept
    {
      List<Ref<T>> items;
      items.reserve(_items.size());
      for (const auto &entry : _items)
      {
        if (entry)
        {
          items.push_back(ShareRef(*entry));
        }
      }
      return items;
    }

    /// @brief The objects in the set that are still alive, held weakly, for objects that aren't ref-counted:
    /// one can go while the caller goes through them.
    KRYS_NODISCARD List<WeakPtr<T>> WeakItems() const noexcept
    {
      List<WeakPtr<T>> items;
      items.reserve(_items.size());
      for (const auto &entry : _items)
      {
        if (entry)
        {
          items.push_back(entry);
        }
      }
      return items;
    }

    /// @brief Empties the set, returning the objects in it that are still alive.
    KRYS_NODISCARD List<Ref<T>> Take() noexcept
    {
      auto items = Items();
      _items.clear();
      _places = nullptr;
      _maxItems = MaxUnindexedItems;
      return items;
    }

  private:
    /// @brief Where @p item is in the list, or the list's size if it isn't in it.
    KRYS_NODISCARD size_t PlaceOf(const T &item) const noexcept
    {
      if (_places)
      {
        const auto place = _places->find(&item);
        return place != _places->end() && _items[place->second].get() == &item ? place->second
                                                                               : _items.size();
      }
      return static_cast<size_t>(
        std::ranges::find_if(_items, [&](const WeakPtr<T> &entry) { return entry.get() == &item; })
        - _items.begin());
    }

    /// @brief Drops the items that have gone, and has the next ones dropped once there are twice as many, so
    /// that it's rare however many there are.
    void DropMissing() noexcept
    {
      std::erase_if(_items, [](const WeakPtr<T> &entry) { return !entry; });
      _maxItems = std::max(MaxUnindexedItems, _items.size() * 2);
      if (_items.size() < MaxUnindexedItems)
      {
        _places = nullptr;
        return;
      }
      _places = CreateUnique<HashMap<const T *, uint32>>();
      _places->reserve(_maxItems);
      for (auto place = 0u; place < _items.size(); ++place)
      {
        _places->insert_or_assign(_items[place].get(), place);
      }
    }
  };
}
