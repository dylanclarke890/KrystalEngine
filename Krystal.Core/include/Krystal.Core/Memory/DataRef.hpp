#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include <utility>

namespace krys
{
  /// @brief A copy-on-write reference to a shared value: copies share it until one of them calls `Access()`.
  /// @tparam TRefCounted What counts the references: `ThreadSafeRefCounted` if threads share the value.
  /// @note It's never null, except once moved from.
  template <typename T, template <typename> typename TRefCounted = RefCounted>
  class DataRef
  {
  private:
    struct Box final : TRefCounted<Box>
    {
      T Value;

      Box() noexcept : Value()
      {
      }

      explicit Box(const T &value) noexcept : Value(value)
      {
      }

      explicit Box(T &&value) noexcept : Value(krys::move(value))
      {
      }
    };

    Ref<Box> _box;

  public:
    /// @brief A value of its own, default constructed.
    DataRef() noexcept : _box(AdoptRef(*new Box))
    {
    }

    explicit DataRef(T &&value) noexcept : _box(AdoptRef(*new Box(krys::move(value))))
    {
    }

    constexpr DataRef(const DataRef &other) noexcept : _box(other._box)
    {
    }

    constexpr DataRef &operator=(const DataRef &other) noexcept = default;

    constexpr DataRef(DataRef &&) noexcept = default;

    constexpr DataRef &operator=(DataRef &&) noexcept = default;

    KRYS_NODISCARD constexpr KRYS_ALWAYS_INLINE operator const T &() const noexcept KRYS_LIFETIME_BOUND
    {
      return _box->Value;
    }

    KRYS_NODISCARD constexpr KRYS_ALWAYS_INLINE const T *get() const noexcept KRYS_LIFETIME_BOUND
    {
      return &_box->Value;
    }

    KRYS_NODISCARD constexpr KRYS_ALWAYS_INLINE const T &operator*() const noexcept KRYS_LIFETIME_BOUND
    {
      return _box->Value;
    }

    KRYS_NODISCARD constexpr KRYS_ALWAYS_INLINE const T *operator->() const noexcept KRYS_LIFETIME_BOUND
    {
      return &_box->Value;
    }

    /// @brief The value for writing, copied first if it's shared.
    KRYS_NODISCARD constexpr T &Access() noexcept KRYS_LIFETIME_BOUND
    {
      if (!_box->HasOneRef())
      {
        _box = AdoptRef(*new Box(std::as_const(_box->Value)));
      }
      return _box->Value;
    }

    KRYS_NODISCARD constexpr bool operator==(const DataRef &other) const noexcept
    {
      return _box.get() == other._box.get() || _box->Value == other._box->Value;
    }
  };
}
