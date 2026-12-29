#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Numeric.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <new>
#include <utility>

namespace krys
{
  /// @brief A list whose copies share its elements until one of them is changed, so that copying it costs
  /// the same however many there are. It's one pointer, to a single allocation, or null when empty.
  /// @note Anything that gives access to change its elements copies them first if they're shared, so go over
  /// them through a `const` list, or `Items`, where they aren't changed.
  /// @warning It isn't thread-safe: copies that share elements must be on one thread.
  template <typename T>
  class SharedList
  {
  private:
    struct Header
    {
      uint32 Sharers;
      uint32 Size;
      uint32 Capacity;
    };

    Header *_header {nullptr};

  public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T &;
    using const_reference = const T &;
    using iterator = T *;
    using const_iterator = const T *;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    SharedList() noexcept = default;

    SharedList(const SharedList &other) noexcept : _header(other._header)
    {
      if (_header)
      {
        ++_header->Sharers;
      }
    }

    SharedList(SharedList &&other) noexcept : _header(std::exchange(other._header, nullptr))
    {
    }

    ~SharedList() noexcept
    {
      Release();
    }

    SharedList &operator=(const SharedList &other) noexcept
    {
      auto copy = other;
      swap(copy);
      return *this;
    }

    SharedList &operator=(SharedList &&other) noexcept
    {
      auto moved = krys::move(other);
      swap(moved);
      return *this;
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return size() == 0;
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return _header ? _header->Size : 0;
    }

    KRYS_NODISCARD size_t capacity() const noexcept
    {
      return _header ? _header->Capacity : 0;
    }

    KRYS_NODISCARD const T *data() const noexcept KRYS_LIFETIME_BOUND
    {
      return _header ? ElementsOf(_header) : nullptr;
    }

    KRYS_NODISCARD T *data() noexcept KRYS_LIFETIME_BOUND
    {
      Unshare();
      return _header ? ElementsOf(_header) : nullptr;
    }

    KRYS_NODISCARD const_iterator begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return data();
    }

    KRYS_NODISCARD const_iterator end() const noexcept KRYS_LIFETIME_BOUND
    {
      return data() + size();
    }

    KRYS_NODISCARD iterator begin() noexcept KRYS_LIFETIME_BOUND
    {
      return data();
    }

    KRYS_NODISCARD iterator end() noexcept KRYS_LIFETIME_BOUND
    {
      return data() + size();
    }

    KRYS_NODISCARD const_reverse_iterator rbegin() const noexcept KRYS_LIFETIME_BOUND
    {
      return const_reverse_iterator(end());
    }

    KRYS_NODISCARD const_reverse_iterator rend() const noexcept KRYS_LIFETIME_BOUND
    {
      return const_reverse_iterator(begin());
    }

    KRYS_NODISCARD reverse_iterator rbegin() noexcept KRYS_LIFETIME_BOUND
    {
      return reverse_iterator(end());
    }

    KRYS_NODISCARD reverse_iterator rend() noexcept KRYS_LIFETIME_BOUND
    {
      return reverse_iterator(begin());
    }

    KRYS_NODISCARD const T &operator[](size_t index) const noexcept KRYS_LIFETIME_BOUND
    {
      krys_debug_assert(index < size());
      return data()[index];
    }

    KRYS_NODISCARD T &operator[](size_t index) noexcept KRYS_LIFETIME_BOUND
    {
      krys_debug_assert(index < size());
      return data()[index];
    }

    KRYS_NODISCARD const T &front() const noexcept KRYS_LIFETIME_BOUND
    {
      return (*this)[0];
    }

    KRYS_NODISCARD T &front() noexcept KRYS_LIFETIME_BOUND
    {
      return (*this)[0];
    }

    KRYS_NODISCARD const T &back() const noexcept KRYS_LIFETIME_BOUND
    {
      return (*this)[size() - 1];
    }

    KRYS_NODISCARD T &back() noexcept KRYS_LIFETIME_BOUND
    {
      return (*this)[size() - 1];
    }

    void reserve(size_t capacity) noexcept
    {
      if (capacity > this->capacity())
      {
        Reallocate(capacity);
      }
    }

    template <typename... TArgs>
    T &emplace_back(TArgs &&...args) noexcept KRYS_LIFETIME_BOUND
    {
      if (size() < capacity() && !IsShared())
      {
        auto *added = std::construct_at(ElementsOf(_header) + _header->Size, std::forward<TArgs>(args)...);
        ++_header->Size;
        return *added;
      }
      // The arguments may be of one of its elements.
      auto element = T(std::forward<TArgs>(args)...);
      Reallocate(size() < capacity() ? capacity() : std::max<size_t>(size() + 1, size() + size() / 2));
      auto *added = std::construct_at(ElementsOf(_header) + _header->Size, krys::move(element));
      ++_header->Size;
      return *added;
    }

    void push_back(const T &element) noexcept
    {
      (void)emplace_back(element);
    }

    void push_back(T &&element) noexcept
    {
      (void)emplace_back(krys::move(element));
    }

    /// @param at Where to put it, which is found before anything that may copy its elements.
    iterator insert(const_iterator at, T element) noexcept KRYS_LIFETIME_BOUND
    {
      const auto index = at - std::as_const(*this).begin();
      (void)emplace_back(krys::move(element));
      std::rotate(begin() + index, end() - 1, end());
      return begin() + index;
    }

    void clear() noexcept
    {
      Release();
      _header = nullptr;
    }

    void swap(SharedList &other) noexcept
    {
      std::swap(_header, other._header);
    }

    /// @brief Whether other lists have the same elements, so that changing them copies them.
    KRYS_NODISCARD bool IsShared() const noexcept
    {
      return _header && _header->Sharers > 1;
    }

    /// @brief The list, to go over without copying its elements.
    KRYS_NODISCARD const SharedList &Items() const noexcept KRYS_LIFETIME_BOUND
    {
      return *this;
    }

    KRYS_NODISCARD friend bool operator==(const SharedList &a, const SharedList &b) noexcept
    {
      return a._header == b._header || std::ranges::equal(a, b);
    }

  private:
    KRYS_NODISCARD static constexpr size_t Offset() noexcept
    {
      static_assert(alignof(T) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__);
      return (sizeof(Header) + alignof(T) - 1) / alignof(T) * alignof(T);
    }

    KRYS_NODISCARD static T *ElementsOf(Header *header) noexcept
    {
      return std::launder(reinterpret_cast<T *>(reinterpret_cast<std::byte *>(header) + Offset()));
    }

    void Unshare() noexcept
    {
      if (IsShared())
      {
        Reallocate(size());
      }
    }

    /// @brief Has its elements by itself, with room for @p capacity.
    void Reallocate(size_t capacity) noexcept
    {
      auto *header = std::construct_at(static_cast<Header *>(::operator new(Offset() + capacity * sizeof(T))),
                                       Header {.Sharers = 1,
                                               .Size = static_cast<uint32>(size()),
                                               .Capacity = static_cast<uint32>(capacity)});
      if (_header)
      {
        auto *elements = ElementsOf(_header);
        auto *to = reinterpret_cast<T *>(reinterpret_cast<std::byte *>(header) + Offset());
        if (IsShared())
        {
          std::uninitialized_copy_n(static_cast<const T *>(elements), _header->Size, to);
        }
        else
        {
          std::uninitialized_move_n(elements, _header->Size, to);
        }
      }
      Release();
      _header = header;
    }

    void Release() noexcept
    {
      if (_header && --_header->Sharers == 0)
      {
        std::destroy_n(ElementsOf(_header), _header->Size);
        ::operator delete(_header);
      }
    }
  };
}
