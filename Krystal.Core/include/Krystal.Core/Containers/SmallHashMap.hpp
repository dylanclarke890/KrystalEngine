#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Move.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace krys
{
  /// @brief A map for a few elements: up to @p N are kept inline and searched in turn, so it allocates and
  /// hashes only once it grows past them.
  ///
  /// It has `std::unordered_map`'s interface as far as that's needed, but its elements stay in the order they
  /// were added, and none can be erased but all.
  /// @note Inserting can move every element, so references, pointers and iterators into it don't survive it.
  template <typename TKey, typename TValue, unsigned N = 8>
  class SmallHashMap
  {
  public:
    using key_type = TKey;
    using mapped_type = TValue;
    using value_type = std::pair<TKey, TValue>;
    using size_type = size_t;
    using iterator = typename SmallList<value_type, N>::iterator;
    using const_iterator = typename SmallList<value_type, N>::const_iterator;

  private:
    SmallList<value_type, N> _elements;

    /// @brief Where each is in those, once there are more than @p N.
    HashMap<TKey, size_t> _indices;

  public:
    KRYS_NODISCARD iterator begin() noexcept
    {
      return _elements.begin();
    }

    KRYS_NODISCARD iterator end() noexcept
    {
      return _elements.end();
    }

    KRYS_NODISCARD const_iterator begin() const noexcept
    {
      return _elements.begin();
    }

    KRYS_NODISCARD const_iterator end() const noexcept
    {
      return _elements.end();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return _elements.size();
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return _elements.empty();
    }

    KRYS_NODISCARD iterator find(const TKey &key) noexcept
    {
      return begin() + static_cast<ptrdiff_t>(IndexOf(key));
    }

    KRYS_NODISCARD const_iterator find(const TKey &key) const noexcept
    {
      return begin() + static_cast<ptrdiff_t>(IndexOf(key));
    }

    KRYS_NODISCARD bool contains(const TKey &key) const noexcept
    {
      return IndexOf(key) < size();
    }

    /// @brief Adds @p key with a value made of @p arguments, unless it's there.
    /// @return The key's element, and whether it's new.
    template <typename... TArguments>
    std::pair<iterator, bool> try_emplace(const TKey &key, TArguments &&...arguments) noexcept
    {
      const auto index = IndexOf(key);
      if (index < size())
      {
        return {begin() + static_cast<ptrdiff_t>(index), false};
      }
      _elements.emplace_back(key, TValue(std::forward<TArguments>(arguments)...));
      if (size() == N + 1)
      {
        for (size_t added = 0; added < size(); ++added)
        {
          _indices.emplace(_elements[added].first, added);
        }
      }
      else if (size() > N)
      {
        _indices.emplace(key, index);
      }
      return {begin() + static_cast<ptrdiff_t>(index), true};
    }

    std::pair<iterator, bool> insert_or_assign(const TKey &key, TValue value) noexcept
    {
      const auto index = IndexOf(key);
      if (index < size())
      {
        _elements[index].second = krys::move(value);
        return {begin() + static_cast<ptrdiff_t>(index), false};
      }
      return try_emplace(key, krys::move(value));
    }

    KRYS_NODISCARD TValue &operator[](const TKey &key) noexcept
    {
      return try_emplace(key).first->second;
    }

    void reserve(size_t count) noexcept
    {
      _elements.reserve(count);
      if (count > N)
      {
        _indices.reserve(count);
      }
    }

    void clear() noexcept
    {
      _elements.clear();
      _indices.clear();
    }

  private:
    /// @brief Where @p key is in the elements, or how many there are if it isn't.
    KRYS_NODISCARD size_t IndexOf(const TKey &key) const noexcept
    {
      if (size() > N)
      {
        const auto found = _indices.find(key);
        return found != _indices.end() ? found->second : size();
      }
      size_t index = 0;
      while (index < size() && !(_elements[index].first == key))
      {
        ++index;
      }
      return index;
    }
  };
}
