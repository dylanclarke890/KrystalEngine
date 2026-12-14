#pragma once

#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

#include <tuple>

namespace krys::web::css
{
  /// @brief A @p T held on the heap, for a value type that contains itself (an image whose `image-set()`
  /// holds images, say). It copies, compares, serialises and visits as the @p T it holds.
  /// @note A moved-from `Indirect` holds nothing, and may only be assigned to or destroyed.
  template <typename T>
  class Indirect
  {
  private:
    UniquePtr<T> _value;

  public:
    explicit Indirect(T value) noexcept : _value(CreateUnique<T>(krys::move(value)))
    {
    }

    Indirect(const Indirect &other) noexcept : _value(CreateUnique<T>(*other._value))
    {
    }

    Indirect(Indirect &&) noexcept = default;

    Indirect &operator=(const Indirect &other) noexcept
    {
      if (this != &other)
      {
        _value = CreateUnique<T>(*other._value);
      }
      return *this;
    }

    Indirect &operator=(Indirect &&) noexcept = default;

    ~Indirect() noexcept = default;

    KRYS_NODISCARD const T &operator*() const noexcept
    {
      return *_value;
    }

    KRYS_NODISCARD const T *operator->() const noexcept
    {
      return _value.get();
    }

    KRYS_NODISCARD bool operator==(const Indirect &other) const noexcept
    {
      return *_value == *other._value;
    }
  };

  template <size_t I, typename T>
  KRYS_NODISCARD const T &get(const Indirect<T> &value) noexcept
  {
    static_assert(!I);
    return *value;
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<Indirect<T>> = true;
}

namespace krys::web::css::traits
{
  /// @brief As the @p T it holds.
  template <typename T>
  struct Parse<Indirect<T>>
  {
    KRYS_NODISCARD Maybe<Indirect<T>> operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &options) noexcept
    {
      auto value = css::Parse<T>(tokens, state, options);
      return value ? Maybe<Indirect<T>> {Indirect<T> {krys::move(*value)}} : null;
    }
  };
}

namespace std
{
  template <typename T>
  class tuple_size<krys::web::css::Indirect<T>> : public std::integral_constant<size_t, 1>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::Indirect<T>>
  {
  public:
    using type = T;
  };
}
