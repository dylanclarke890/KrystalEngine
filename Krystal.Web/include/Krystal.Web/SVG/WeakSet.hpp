#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include <algorithm>

namespace krys::web::svg
{
  /// @brief A set of objects held weakly: one that has gone is dropped as the set changes, and left out as
  /// it's read.
  template <typename T>
  class WeakSet final
  {
  private:
    List<WeakPtr<T>> _items;

  public:
    /// @brief Adds @p item, unless it's in the set already.
    void Add(T &item) noexcept
    {
      std::erase_if(_items, [](const WeakPtr<T> &entry) { return !entry; });
      if (!Contains(item))
      {
        _items.push_back(CreateWeakPtr(&item));
      }
    }

    void Remove(T &item) noexcept
    {
      std::erase_if(_items, [&](const WeakPtr<T> &entry) { return !entry || entry.get() == &item; });
    }

    KRYS_NODISCARD bool Contains(const T &item) const noexcept
    {
      return std::ranges::any_of(_items, [&](const WeakPtr<T> &entry) { return entry.get() == &item; });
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
      return items;
    }
  };
}
