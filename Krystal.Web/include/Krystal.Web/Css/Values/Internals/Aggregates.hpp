/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Core/Containers/RefCountedFixedList.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include <algorithm>
#include <functional>
#include <initializer_list>
#include <ranges>
#include <tuple>

namespace krys::web::css
{
#pragma region Serialisation

  /// @brief What goes between the members of a tuple-like or range-like @p T when it's serialised; null for
  /// nothing.
  template <typename T>
  constexpr Maybe<ValueSeparator> SerialisationSeparator = null;

  /// @brief Whether a tuple-like @p T of two or four members leaves out those that repeat the others when
  /// it's serialised, as `margin` does.
  template <typename T>
  constexpr bool SerialisationCoalescing = false;

  /// @brief `SerialisationSeparator<T>` as text.
  template <typename T>
  constexpr CSSOMStringView SerialisationSeparatorString =
    SerialisationSeparator<T> ? CSSOMStringView {ToCssText(*SerialisationSeparator<T>)} : CSSOMStringView {};

#define KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, separator)                                           \
  template <>                                                                                                \
  constexpr inline ::krys::Maybe<::krys::web::css::ValueSeparator>                                           \
    krys::web::css::SerialisationSeparator<T> = separator;

#pragma endregion

#pragma region Helper Macros

  /// @brief Defines a simple `get()` implementation for a single value `name`.
#define KRYS_DEFINE_TYPE_WRAPPER_GET(T, name)                                                                \
  template <size_t>                                                                                          \
  KRYS_NODISCARD const auto &get(const T &wrapper) noexcept                                                  \
  {                                                                                                          \
    return wrapper.name;                                                                                     \
  }

/// @brief Defines tuple-like conformance for a type with `numberOfArguments` arguments.
#define KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                             \
  namespace std                                                                                              \
  {                                                                                                          \
    template <>                                                                                              \
    class tuple_size<T> : public std::integral_constant<size_t, numberOfArguments>                           \
    {                                                                                                        \
    };                                                                                                       \
                                                                                                             \
    template <size_t I>                                                                                      \
    class tuple_element<I, T>                                                                                \
    {                                                                                                        \
    public:                                                                                                  \
      using type = decltype(get<I>(std::declval<T>()));                                                      \
    };                                                                                                       \
  }                                                                                                          \
                                                                                                             \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsTupleLike<T> = true;

/// @brief Defines tuple-like conformance and that the type should be serialized as space separated.
#define KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Space)

/// @brief Defines tuple-like conformance and that the type should be serialized as coalescing and space
/// separated.
#define KRYS_DEFINE_COALESCING_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                  \
  static_assert(numberOfArguments == 2 || numberOfArguments == 4);                                           \
  KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                   \
  template <>                                                                                                \
  constexpr inline bool krys::web::css::SerialisationCoalescing<T> = true;

/// @brief Defines tuple-like conformance and that the type should be serialized as comma separated.
#define KRYS_DEFINE_COMMA_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Comma)

/// @brief Defines tuple-like conformance and that the type should be serialized as slash separated.
#define KRYS_DEFINE_SLASH_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Slash)

/// @brief Defines tuple-like conformance for a wrapper type.
#define KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(T) KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, 1)

/// @brief Defines variant-like conformance for a type.
#define KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(T)                                                              \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsVariantLike<T> = true;

/// @brief Defines tokens-like conformance for a type.
#define KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsRangeLike<T> = true;

/// @brief Defines tokens-like conformance and that the type should be serialized as space separated.
#define KRYS_DEFINE_SPACE_SEPARATED_RANGE_LIKE_CONFORMANCE(T)                                                \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                      \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Space)

/// @brief Defines a tokens-like conformance and that the type should be serialized as comma separated.
#define KRYS_DEFINE_COMMA_SEPARATED_RANGE_LIKE_CONFORMANCE(T)                                                \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                      \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Comma)

  template <typename T>
  constexpr bool TreatAsOptionalLike<Maybe<T>> = true;

  template <typename T, typename TTraits>
  constexpr bool TreatAsOptionalLike<Markable<T, TTraits>> = true;

  template <typename... Ts>
  constexpr inline bool TreatAsTupleLike<std::tuple<Ts...>> = true;

  template <typename... Ts>
  constexpr inline bool TreatAsVariantLike<Variant<Ts...>> = true;

#pragma endregion

#pragma region Identifiers

  /// @brief Used to represent an arbitrary custom identifier.
  struct CustomIdentifier
  {
    CSSOMStringAtom Value;

    bool operator==(const CustomIdentifier &) const noexcept = default;

    bool operator==(const CSSOMStringAtom &other) const noexcept
    {
      return Value == other;
    }
  };

  /// @brief Used to represent an arbitrary property identifier.
  struct PropertyIdentifier
  {
    PropertyId Value;

    constexpr bool operator==(const PropertyIdentifier &) const = default;
  };

#pragma endregion

#pragma region FunctionNotation

  template <ValueId C, typename T>
  struct FunctionNotation
  {
    constexpr static auto Name = C;

    T Parameters;

    // Forward * and -> to the parameters for convenience.
    KRYS_NODISCARD constexpr const T &operator*() const noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr T &operator*() noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr const T *operator->() const noexcept
    {
      return &Parameters;
    }

    KRYS_NODISCARD constexpr T *operator->() noexcept
    {
      return &Parameters;
    }

    KRYS_NODISCARD constexpr operator const T &() const noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr operator T &() noexcept
    {
      return Parameters;
    }

    constexpr bool operator==(const FunctionNotation<C, T> &) const noexcept = default;
  };

  // Deduction guide for getter/setters that return values and take r-value references.
  template <typename Keyword, typename T>
  FunctionNotation(Keyword, T) -> FunctionNotation<Keyword::Value, T>;

  template <size_t, ValueId C, typename T>
  KRYS_NODISCARD constexpr const auto &get(const FunctionNotation<C, T> &function) noexcept
  {
    return function.Parameters;
  }

  template <ValueId C, typename T>
  constexpr inline bool TreatAsTupleLike<FunctionNotation<C, T>> = true;

#pragma endregion

#pragma region SpaceSeparatedArray

  /// @brief Wraps a fixed size list of elements of a single type, semantically marking them as serializing as
  /// "space separated".
  template <typename T, size_t N>
  struct SpaceSeparatedArray
  {
    using Array = std::array<T, N>;
    using value_type = T;

    std::array<T, N> Value;

    template <typename... Ts>
    requires(sizeof...(Ts) == N && krys::AllTrue<ConvertibleTo<Ts, T>...>)
    constexpr SpaceSeparatedArray(Ts... values) noexcept : Value {static_cast<T>(std::forward<Ts>(values))...}
    {
    }

    constexpr SpaceSeparatedArray(std::array<T, N> &&array) noexcept : Value(krys::move(array))
    {
    }

    constexpr bool operator==(const SpaceSeparatedArray<T, N> &) const noexcept = default;
  };

  template <typename T, typename... Ts>
  requires(krys::AllTrue<ConvertibleTo<Ts, T>...>)
  SpaceSeparatedArray(T, Ts...) -> SpaceSeparatedArray<T, 1 + sizeof...(Ts)>;

  template <size_t I, typename T, size_t N>
  KRYS_NODISCARD decltype(auto) get(const SpaceSeparatedArray<T, N> &array) noexcept
  {
    return std::get<I>(array.Value);
  }

  template <typename T, size_t N>
  constexpr inline bool TreatAsTupleLike<SpaceSeparatedArray<T, N>> = true;

  template <typename T, size_t N>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedArray<T, N>> =
    ValueSeparator::Space;

  /// @brief Convenience for representing a two element array.
  template <typename T>
  using SpaceSeparatedPair = SpaceSeparatedArray<T, 2uz>;

#pragma endregion

#pragma region MinimallySerialisingSpaceSeparatedPair

  /// @brief Wraps a pair of elements of a single type, semantically marking them as serializing as "space
  /// separated" and "minimally serializing".
  template <typename T>
  struct MinimallySerialisingSpaceSeparatedPair
  {
    using Array = SpaceSeparatedPair<T>;
    using value_type = T;

    SpaceSeparatedPair<T> Value;

    constexpr MinimallySerialisingSpaceSeparatedPair(T p1, T p2) noexcept
        : Value {krys::move(p1), krys::move(p2)}
    {
    }

    constexpr MinimallySerialisingSpaceSeparatedPair(SpaceSeparatedPair<T> &&array) noexcept
        : Value {krys::move(array)}
    {
    }

    KRYS_NODISCARD constexpr bool
      operator==(const MinimallySerialisingSpaceSeparatedPair<T> &) const noexcept = default;

    KRYS_NODISCARD constexpr const T &first() const noexcept
    {
      return get<0>(Value);
    }

    KRYS_NODISCARD constexpr const T &second() const noexcept
    {
      return get<1>(Value);
    }
  };

  template <size_t I, typename T>
  KRYS_NODISCARD decltype(auto) get(const MinimallySerialisingSpaceSeparatedPair<T> &size) noexcept
  {
    return get<I>(size.Value);
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<MinimallySerialisingSpaceSeparatedPair<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<MinimallySerialisingSpaceSeparatedPair<T>> =
    ValueSeparator::Space;

  template <typename T>
  constexpr inline bool SerialisationCoalescing<MinimallySerialisingSpaceSeparatedPair<T>> = true;

#pragma endregion

#pragma region CommaSeparatedArray

  /// @brief Wraps a fixed size list of elements of a single type, semantically marking them as serializing as
  /// "comma separated".
  template <typename T, size_t N>
  struct CommaSeparatedArray
  {
    using Array = std::array<T, N>;
    using value_type = T;

    std::array<T, N> Value;

    template <typename... Ts>
    requires(sizeof...(Ts) == N && krys::AllTrue<ConvertibleTo<Ts, T>...>)
    constexpr CommaSeparatedArray(Ts... values) noexcept : Value {static_cast<T>(std::forward<Ts>(values))...}
    {
    }

    constexpr CommaSeparatedArray(std::array<T, N> &&array) noexcept : Value(krys::move(array))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const CommaSeparatedArray<T, N> &) const noexcept = default;
  };

  template <typename T, typename... Ts>
  requires(krys::AllTrue<ConvertibleTo<Ts, T>...>)
  CommaSeparatedArray(T, Ts...) -> CommaSeparatedArray<T, 1 + sizeof...(Ts)>;

  template <size_t I, typename T, size_t N>
  KRYS_NODISCARD constexpr decltype(auto) get(const CommaSeparatedArray<T, N> &array) noexcept
  {
    return std::get<I>(array.Value);
  }

  template <typename T, size_t N>
  constexpr inline auto TreatAsTupleLike<CommaSeparatedArray<T, N>> = true;

  template <typename T, size_t N>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedArray<T, N>> =
    ValueSeparator::Comma;

  // Convenience for representing a two element array.
  template <typename T>
  using CommaSeparatedPair = CommaSeparatedArray<T, 2>;

#pragma endregion

#pragma region SpaceSeparatedList

  /// @brief Wraps a variable number of elements of a single type, semantically marking them as serializing as
  /// "space separated".
  template <typename T, size_t inlineCapacity = 0>
  struct SpaceSeparatedList
  {
    using Container = krys::SmallList<T, inlineCapacity>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    Container Value;

    SpaceSeparatedList() noexcept = default;

    SpaceSeparatedList(std::initializer_list<T> initializerList) noexcept : Value {initializerList}
    {
    }

    SpaceSeparatedList(Container &&container) noexcept : Value {krys::move(container)}
    {
    }

    template <std::ranges::input_range TRange>
    SpaceSeparatedList(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    const_iterator begin() const noexcept
    {
      return Value.begin();
    }

    const_iterator end() const noexcept
    {
      return Value.end();
    }

    const_reverse_iterator rbegin() const noexcept
    {
      return Value.rbegin();
    }

    const_reverse_iterator rend() const noexcept
    {
      return Value.rend();
    }

    bool empty() const noexcept
    {
      return Value.empty();
    }

    size_t size() const noexcept
    {
      return Value.size();
    }

    const T &operator[](size_t i) const noexcept
    {
      return Value[i];
    }

    bool operator==(const SpaceSeparatedList &) const noexcept = default;
  };

  template <typename T, size_t N>
  constexpr inline auto TreatAsRangeLike<SpaceSeparatedList<T, N>> = true;

  template <typename T, size_t N>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedList<T, N>> =
    ValueSeparator::Space;

#pragma endregion

#pragma region CommaSeparatedList

  /// @brief Wraps a variable number of elements of a single type, semantically marking them as serializing as
  /// "comma separated".
  template <typename T, size_t inlineCapacity = 0>
  struct CommaSeparatedList
  {
    using Container = krys::SmallList<T, inlineCapacity>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    Container Value;

    CommaSeparatedList() noexcept = default;

    CommaSeparatedList(std::initializer_list<T> initializerList) noexcept : Value {initializerList}
    {
    }

    CommaSeparatedList(Container &&container) noexcept : Value {krys::move(container)}
    {
    }

    template <std::ranges::input_range TRange>
    CommaSeparatedList(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    KRYS_NODISCARD const_iterator begin() const noexcept
    {
      return Value.begin();
    }

    KRYS_NODISCARD const_iterator end() const noexcept
    {
      return Value.end();
    }

    KRYS_NODISCARD const_reverse_iterator rbegin() const noexcept
    {
      return Value.rbegin();
    }

    KRYS_NODISCARD const_reverse_iterator rend() const noexcept
    {
      return Value.rend();
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return Value.empty();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return Value.size();
    }

    KRYS_NODISCARD const T &operator[](size_t i) const noexcept
    {
      return Value[i];
    }

    KRYS_NODISCARD bool operator==(const CommaSeparatedList &) const noexcept = default;
  };

  template <typename T, size_t N>
  constexpr inline auto TreatAsRangeLike<CommaSeparatedList<T, N>> = true;

  template <typename T, size_t N>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedList<T, N>> =
    ValueSeparator::Comma;

#pragma endregion

#pragma region CommaSeparatedListHashSet

  /// @brief Wraps an insertion-ordered set, semantically marking it as serializing as "comma separated".
  template <typename T>
  struct CommaSeparatedListHashSet
  {
    using Container = krys::ListHashSet<T>;
    using const_iterator = typename Container::const_iterator;
    using value_type = typename Container::value_type;

    Container Value;

    CommaSeparatedListHashSet() = default;

    CommaSeparatedListHashSet(std::initializer_list<T> initializerList) : Value {initializerList}
    {
    }

    CommaSeparatedListHashSet(Container &&container) : Value {krys::move(container)}
    {
    }

    template <std::ranges::input_range TRange>
    CommaSeparatedListHashSet(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    const_iterator begin() const noexcept
    {
      return Value.begin();
    }

    const_iterator end() const noexcept
    {
      return Value.end();
    }

    bool empty() const noexcept
    {
      return Value.empty();
    }

    size_t size() const noexcept
    {
      return Value.size();
    }

    bool contains(const T &item) const
    {
      return Value.contains(item);
    }

    bool operator==(const CommaSeparatedListHashSet &) const = default;
  };

  template <typename T>
  constexpr inline auto TreatAsRangeLike<CommaSeparatedListHashSet<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedListHashSet<T>> =
    ValueSeparator::Comma;

#pragma endregion

  // Wraps a variable (though known at construction) number of elements of a single type, semantically marking
  // them as serializing as "space separated".
  template <typename T>
  struct SpaceSeparatedFixedList
  {
    using Container = krys::FixedList<T>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    SpaceSeparatedFixedList() = default;

    SpaceSeparatedFixedList(std::initializer_list<T> initializerList) : Value {initializerList}
    {
    }

    SpaceSeparatedFixedList(Container &&container) : Value {krys::move(container)}
    {
    }

    template <std::ranges::input_range TRange>
    SpaceSeparatedFixedList(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    SpaceSeparatedFixedList(T &&element) : Value {krys::move(element)}
    {
    }

    const_iterator begin() const KRYS_LIFETIME_BOUND
    {
      return Value.begin();
    }

    const_iterator end() const KRYS_LIFETIME_BOUND
    {
      return Value.end();
    }

    const_reverse_iterator rbegin() const KRYS_LIFETIME_BOUND
    {
      return Value.rbegin();
    }

    const_reverse_iterator rend() const KRYS_LIFETIME_BOUND
    {
      return Value.rend();
    }

    bool empty() const
    {
      return Value.empty();
    }

    size_t size() const
    {
      return Value.size();
    }

    const T &operator[](size_t i) const KRYS_LIFETIME_BOUND
    {
      return Value[i];
    }

    const T &front() const KRYS_LIFETIME_BOUND
    {
      return Value.front();
    }

    const T &back() const KRYS_LIFETIME_BOUND
    {
      return Value.back();
    }

    bool operator==(const SpaceSeparatedFixedList &) const = default;

    Container Value;
  };

  template <typename T>
  constexpr inline auto TreatAsRangeLike<SpaceSeparatedFixedList<T>> = true;
  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedFixedList<T>> =
    ValueSeparator::Space;

  // Wraps a variable (though known at construction) number of elements of a single type, semantically marking
  // them as serializing as "comma separated".
  template <typename T>
  struct CommaSeparatedFixedList
  {
    using Container = krys::FixedList<T>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    CommaSeparatedFixedList() = default;

    CommaSeparatedFixedList(std::initializer_list<T> initializerList) : Value {initializerList}
    {
    }

    CommaSeparatedFixedList(Container &&container) : Value {krys::move(container)}
    {
    }

    template <std::ranges::input_range TRange>
    CommaSeparatedFixedList(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    CommaSeparatedFixedList(T &&element) : Value {krys::move(element)}
    {
    }

    const_iterator begin() const KRYS_LIFETIME_BOUND
    {
      return Value.begin();
    }

    const_iterator end() const KRYS_LIFETIME_BOUND
    {
      return Value.end();
    }

    const_reverse_iterator rbegin() const KRYS_LIFETIME_BOUND
    {
      return Value.rbegin();
    }

    const_reverse_iterator rend() const KRYS_LIFETIME_BOUND
    {
      return Value.rend();
    }

    bool empty() const
    {
      return Value.empty();
    }

    size_t size() const
    {
      return Value.size();
    }

    const T &operator[](size_t i) const KRYS_LIFETIME_BOUND
    {
      return Value[i];
    }

    const T &front() const KRYS_LIFETIME_BOUND
    {
      return Value.front();
    }

    const T &back() const KRYS_LIFETIME_BOUND
    {
      return Value.back();
    }

    bool operator==(const CommaSeparatedFixedList &) const = default;

    Container Value;
  };

  template <typename T>
  constexpr inline auto TreatAsRangeLike<CommaSeparatedFixedList<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedFixedList<T>> =
    ValueSeparator::Comma;

  // Wraps a variable (though known at construction) number of elements of a single type in a reference
  // counted container, semantically marking them as serializing as "space separated".
  template <typename T>
  struct SpaceSeparatedRefCountedFixedList
  {
    using Container = krys::RefCountedFixedList<T>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    SpaceSeparatedRefCountedFixedList(T &&value) : Value {Container::Create(krys::move(value))}
    {
    }

    SpaceSeparatedRefCountedFixedList(std::initializer_list<T> initializerList)
        : Value {Container::Create(initializerList)}
    {
    }

    SpaceSeparatedRefCountedFixedList(Ref<Container> &&value) : Value {krys::move(value)}
    {
    }

    template <std::ranges::forward_range TRange>
    SpaceSeparatedRefCountedFixedList(std::from_range_t, TRange &&range) noexcept
        : Value {Container::Create(std::from_range, std::forward<TRange>(range))}
    {
    }

    const_iterator begin() const KRYS_LIFETIME_BOUND
    {
      return Value->begin();
    }

    const_iterator end() const KRYS_LIFETIME_BOUND
    {
      return Value->end();
    }

    const_reverse_iterator rbegin() const KRYS_LIFETIME_BOUND
    {
      return Value->rbegin();
    }

    const_reverse_iterator rend() const KRYS_LIFETIME_BOUND
    {
      return Value->rend();
    }

    bool empty() const
    {
      return Value->empty();
    }

    size_t size() const
    {
      return Value->size();
    }

    const T &operator[](size_t i) const KRYS_LIFETIME_BOUND
    {
      return (*Value)[i];
    }

    const T &front() const KRYS_LIFETIME_BOUND
    {
      return Value->front();
    }

    const T &back() const KRYS_LIFETIME_BOUND
    {
      return Value->back();
    }

    bool operator==(const SpaceSeparatedRefCountedFixedList &other) const
    {
      return ArePointingToEqualData(Value, other.Value);
    }

    Ref<Container> Value;
  };

  template <typename T>
  constexpr inline auto TreatAsRangeLike<SpaceSeparatedRefCountedFixedList<T>> = true;
  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedRefCountedFixedList<T>> =
    ValueSeparator::Space;

  // Wraps a variable (though known at construction) number of elements of a single type in a reference
  // counted container, semantically marking them as serializing as "comma separated".
  template <typename T>
  struct CommaSeparatedRefCountedFixedList
  {
    using Container = krys::RefCountedFixedList<T>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    CommaSeparatedRefCountedFixedList(T &&value) : Value {Container::Create(krys::move(value))}
    {
    }

    CommaSeparatedRefCountedFixedList(std::initializer_list<T> initializerList)
        : Value {Container::Create(initializerList)}
    {
    }

    CommaSeparatedRefCountedFixedList(Ref<Container> &&value) : Value {krys::move(value)}
    {
    }

    template <std::ranges::forward_range TRange>
    CommaSeparatedRefCountedFixedList(std::from_range_t, TRange &&range) noexcept
        : Value {Container::Create(std::from_range, std::forward<TRange>(range))}
    {
    }

    const_iterator begin() const KRYS_LIFETIME_BOUND
    {
      return Value->begin();
    }

    const_iterator end() const KRYS_LIFETIME_BOUND
    {
      return Value->end();
    }

    const_reverse_iterator rbegin() const KRYS_LIFETIME_BOUND
    {
      return Value->rbegin();
    }

    const_reverse_iterator rend() const KRYS_LIFETIME_BOUND
    {
      return Value->rend();
    }

    bool empty() const
    {
      return Value->empty();
    }

    size_t size() const
    {
      return Value->size();
    }

    const T &operator[](size_t i) const KRYS_LIFETIME_BOUND
    {
      return (*Value)[i];
    }

    const T &front() const KRYS_LIFETIME_BOUND
    {
      return Value->front();
    }

    const T &back() const KRYS_LIFETIME_BOUND
    {
      return Value->back();
    }

    bool operator==(const CommaSeparatedRefCountedFixedList &other) const
    {
      return ArePointingToEqualData(Value, other.Value);
    }

    Ref<Container> Value;
  };

  template <typename T>
  constexpr inline auto TreatAsRangeLike<CommaSeparatedRefCountedFixedList<T>> = true;
  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedRefCountedFixedList<T>> =
    ValueSeparator::Comma;

#pragma region SpaceSeparatedTuple

  /// @brief Wraps a variadic list of types, semantically marking them as serializing as "space separated".
  template <typename... Ts>
  struct SpaceSeparatedTuple
  {
    using Tuple = std::tuple<Ts...>;

    std::tuple<Ts...> Value;

    constexpr SpaceSeparatedTuple(Ts &&...values) noexcept
        : Value(std::make_tuple(std::forward<Ts>(values)...))
    {
    }

    constexpr SpaceSeparatedTuple(const Ts &...values) noexcept : Value(std::make_tuple(values...))
    {
    }

    constexpr SpaceSeparatedTuple(std::tuple<Ts...> &&tuple) noexcept : Value(krys::move(tuple))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const SpaceSeparatedTuple<Ts...> &) const = default;
  };

  template <size_t I, typename... Ts>
  KRYS_NODISCARD decltype(auto) get(const SpaceSeparatedTuple<Ts...> &tuple) noexcept
  {
    return std::get<I>(tuple.Value);
  }

  template <typename... Ts>
  constexpr inline bool TreatAsTupleLike<SpaceSeparatedTuple<Ts...>> = true;

  template <typename... Ts>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedTuple<Ts...>> =
    ValueSeparator::Space;

#pragma endregion

#pragma region CommaSeparatedTuple

  /// @brief Wraps a variadic list of types, semantically marking them as serializing as "comma separated".
  template <typename... Ts>
  struct CommaSeparatedTuple
  {
    using Tuple = std::tuple<Ts...>;

    std::tuple<Ts...> Value;

    constexpr CommaSeparatedTuple(Ts &&...values) noexcept
        : Value(std::make_tuple(std::forward<Ts>(values)...))
    {
    }

    constexpr CommaSeparatedTuple(const Ts &...values) noexcept : Value(std::make_tuple(values...))
    {
    }

    constexpr CommaSeparatedTuple(std::tuple<Ts...> &&tuple) noexcept : Value(krys::move(tuple))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const CommaSeparatedTuple<Ts...> &) const noexcept = default;
  };

  template <size_t I, typename... Ts>
  KRYS_NODISCARD decltype(auto) get(const CommaSeparatedTuple<Ts...> &tuple) noexcept
  {
    return std::get<I>(tuple.Value);
  }

  template <typename... Ts>
  constexpr inline bool TreatAsTupleLike<CommaSeparatedTuple<Ts...>> = true;

  template <typename... Ts>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedTuple<Ts...>> =
    ValueSeparator::Comma;

#pragma endregion

#pragma region SpaceSeparatedPoint

  /// @brief Wraps a pair of elements of a single type representing a point, semantically marking them as
  /// serializing as "space separated".
  template <typename T>
  struct SpaceSeparatedPoint
  {
    using Array = SpaceSeparatedPair<T>;
    using value_type = T;

    SpaceSeparatedPair<T> Value;

    constexpr SpaceSeparatedPoint(T p1, T p2) noexcept : Value(krys::move(p1), krys::move(p2))
    {
    }

    constexpr SpaceSeparatedPoint(SpaceSeparatedPair<T> &&array) noexcept : Value(krys::move(array))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const SpaceSeparatedPoint<T> &) const noexcept = default;

    KRYS_NODISCARD const T &x() const noexcept
    {
      return get<0>(Value);
    }

    KRYS_NODISCARD const T &y() const noexcept
    {
      return get<1>(Value);
    }
  };

  template <size_t I, typename T>
  KRYS_NODISCARD decltype(auto) get(const SpaceSeparatedPoint<T> &point) noexcept
  {
    return get<I>(point.Value);
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<SpaceSeparatedPoint<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedPoint<T>> =
    ValueSeparator::Space;

#pragma endregion

#pragma region SpaceSeparatedSize

  /// @brief Wraps a pair of elements of a single type representing a size, semantically marking them as
  /// serializing as "space separated".
  template <typename T>
  struct SpaceSeparatedSize
  {
    using Array = SpaceSeparatedPair<T>;
    using value_type = T;

    SpaceSeparatedPair<T> Value;

    constexpr SpaceSeparatedSize(T p1, T p2) noexcept : Value(krys::move(p1), krys::move(p2))
    {
    }

    constexpr SpaceSeparatedSize(SpaceSeparatedPair<T> &&array) noexcept : Value(krys::move(array))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const SpaceSeparatedSize<T> &) const noexcept = default;

    KRYS_NODISCARD const T &Width() const noexcept
    {
      return get<0>(Value);
    }

    KRYS_NODISCARD const T &Height() const noexcept
    {
      return get<1>(Value);
    }
  };

  template <size_t I, typename T>
  KRYS_NODISCARD decltype(auto) get(const SpaceSeparatedSize<T> &size) noexcept
  {
    return get<I>(size.Value);
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<SpaceSeparatedSize<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedSize<T>> =
    ValueSeparator::Space;

#pragma endregion

#pragma region MinimallySerialisingSpaceSeparatedPoint

  /// @brief Wraps a pair of elements of a single type representing a point, semantically marking them as
  /// serializing as "space separated" and "minimally serializing".
  template <typename T>
  struct MinimallySerialisingSpaceSeparatedPoint
  {
    using Array = SpaceSeparatedPair<T>;
    using value_type = T;

    SpaceSeparatedPair<T> Value;

    template <typename U>
    constexpr MinimallySerialisingSpaceSeparatedPoint(U p1) noexcept : Value(p1, p1)
    {
    }

    template <typename U>
    constexpr MinimallySerialisingSpaceSeparatedPoint(U p1, U p2) noexcept
        : Value(krys::move(p1), krys::move(p2))
    {
    }

    constexpr MinimallySerialisingSpaceSeparatedPoint(SpaceSeparatedPair<T> &&array) noexcept
        : Value {krys::move(array)}
    {
    }

    KRYS_NODISCARD constexpr bool
      operator==(const MinimallySerialisingSpaceSeparatedPoint<T> &) const noexcept = default;

    KRYS_NODISCARD const T &x() const noexcept
    {
      return get<0>(Value);
    }

    KRYS_NODISCARD const T &y() const noexcept
    {
      return get<1>(Value);
    }
  };

  template <size_t I, typename T>
  decltype(auto) get(const MinimallySerialisingSpaceSeparatedPoint<T> &point) noexcept
  {
    return get<I>(point.Value);
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<MinimallySerialisingSpaceSeparatedPoint<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<MinimallySerialisingSpaceSeparatedPoint<T>> =
    ValueSeparator::Space;

  template <typename T>
  constexpr inline bool SerialisationCoalescing<MinimallySerialisingSpaceSeparatedPoint<T>> = true;

#pragma endregion

#pragma region MinimallySerialisingSpaceSeparatedSize

  // Wraps a pair of elements of a single type representing a size, semantically marking them as serializing
  // as "space separated" and "minimally serializing".
  template <typename T>
  struct MinimallySerialisingSpaceSeparatedSize
  {
    using Array = SpaceSeparatedPair<T>;
    using value_type = T;

    SpaceSeparatedPair<T> Value;

    template <typename U>
    constexpr MinimallySerialisingSpaceSeparatedSize(const U &p1) noexcept : Value(p1, p1)
    {
    }

    template <typename U>
    constexpr MinimallySerialisingSpaceSeparatedSize(U p1, U p2) noexcept
        : Value(krys::move(p1), krys::move(p2))
    {
    }

    constexpr MinimallySerialisingSpaceSeparatedSize(SpaceSeparatedPair<T> &&array) noexcept
        : Value(krys::move(array))
    {
    }

    KRYS_NODISCARD constexpr bool
      operator==(const MinimallySerialisingSpaceSeparatedSize<T> &) const noexcept = default;

    KRYS_NODISCARD constexpr const T &Width() const noexcept
    {
      return get<0>(Value);
    }

    KRYS_NODISCARD constexpr const T &Height() const noexcept
    {
      return get<1>(Value);
    }
  };

  template <size_t I, typename T>
  KRYS_NODISCARD decltype(auto) get(const MinimallySerialisingSpaceSeparatedSize<T> &size) noexcept
  {
    return get<I>(size.Value);
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<MinimallySerialisingSpaceSeparatedSize<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<MinimallySerialisingSpaceSeparatedSize<T>> =
    ValueSeparator::Space;

  template <typename T>
  constexpr inline bool SerialisationCoalescing<MinimallySerialisingSpaceSeparatedSize<T>> = true;

#pragma endregion

#pragma region SpaceSeparatedRectEdges

  /// @brief Wraps a quad of elements of a single type representing the edges of a rect, semantically marking
  /// them as serializing as "space separated".
  template <typename T>
  struct SpaceSeparatedRectEdges : public RectEdges<T>
  {
    using value_type = T;

    constexpr SpaceSeparatedRectEdges(T repeat) noexcept : RectEdges<T> {repeat, repeat, repeat, repeat}
    {
    }

    constexpr SpaceSeparatedRectEdges(T top, T right, T bottom, T left) noexcept
        : RectEdges<T> {krys::move(top), krys::move(right), krys::move(bottom), krys::move(left)}
    {
    }

    constexpr SpaceSeparatedRectEdges(RectEdges<T> &&rectEdges) noexcept
        : RectEdges<T> {krys::move(rectEdges)}
    {
    }

    constexpr bool operator==(const SpaceSeparatedRectEdges<T> &) const noexcept = default;
  };

  template <size_t I, typename T>
  KRYS_NODISCARD const auto &get(const SpaceSeparatedRectEdges<T> &rectEdges) noexcept
  {
    if constexpr (!I)
    {
      return rectEdges.Top();
    }
    else if constexpr (I == 1)
    {
      return rectEdges.Right();
    }
    else if constexpr (I == 2)
    {
      return rectEdges.Bottom();
    }
    else if constexpr (I == 3)
    {
      return rectEdges.Left();
    }
  }

  template <typename T>
  constexpr inline auto TreatAsTupleLike<SpaceSeparatedRectEdges<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedRectEdges<T>> =
    ValueSeparator::Space;

#pragma endregion

#pragma region CommaSeparatedRectEdges

  /// @brief Wraps a quad of elements of a single type representing the edges of a rect, semantically marking
  /// them as serializing as "comma separated".
  template <typename T>
  struct CommaSeparatedRectEdges : public RectEdges<T>
  {
    using value_type = T;

    constexpr CommaSeparatedRectEdges(T repeat) noexcept : RectEdges<T> {repeat, repeat, repeat, repeat}
    {
    }

    constexpr CommaSeparatedRectEdges(T top, T right, T bottom, T left) noexcept
        : RectEdges<T> {krys::move(top), krys::move(right), krys::move(bottom), krys::move(left)}
    {
    }

    constexpr CommaSeparatedRectEdges(RectEdges<T> &&rectEdges) noexcept
        : RectEdges<T> {krys::move(rectEdges)}
    {
    }

    constexpr bool operator==(const CommaSeparatedRectEdges<T> &) const noexcept = default;
  };

  template <size_t I, typename T>
  KRYS_NODISCARD const auto &get(const CommaSeparatedRectEdges<T> &rectEdges) noexcept
  {
    if constexpr (!I)
    {
      return rectEdges.Top();
    }
    else if constexpr (I == 1)
    {
      return rectEdges.Right();
    }
    else if constexpr (I == 2)
    {
      return rectEdges.Bottom();
    }
    else if constexpr (I == 3)
    {
      return rectEdges.Left();
    }
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<CommaSeparatedRectEdges<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedRectEdges<T>> =
    ValueSeparator::Comma;

#pragma endregion

#pragma region MinimallySerialisingSpaceSeparatedRectEdges

  /// @brief A set of 4 values parsed and interpreted in the same manner as defined for the margin shorthand.
  ///
  /// <minimally-serializing-rect-edges> = <type>{1,4}
  ///
  /// - if only 1 value, `a`, is provided, set top, bottom, right & left to `a`.
  /// - if only 2 values, `a` and `b` are provided, set top & bottom to `a`, right & left to `b`.
  /// - if only 3 values, `a`, `b`, and `c` are provided, set top to `a`, right to `b`, bottom to `c`, & left
  /// to `b`.
  ///
  /// As the name implies, the benefit of using this over `SpaceSeparatedRectEdges` directly
  /// is that this will serialize in its minimal form, checking for element equality and only
  /// serializing what is necessary.
  template <typename T>
  struct MinimallySerialisingSpaceSeparatedRectEdges : public RectEdges<T>
  {
    using value_type = T;

    constexpr MinimallySerialisingSpaceSeparatedRectEdges(T all) noexcept : RectEdges<T> {all, all, all, all}
    {
    }

    constexpr MinimallySerialisingSpaceSeparatedRectEdges(T top, T right, T bottom, T left) noexcept
        : RectEdges<T> {krys::move(top), krys::move(right), krys::move(bottom), krys::move(left)}
    {
    }

    constexpr MinimallySerialisingSpaceSeparatedRectEdges(RectEdges<T> &&rectEdges) noexcept
        : RectEdges<T> {krys::move(rectEdges)}
    {
    }

    constexpr bool
      operator==(const MinimallySerialisingSpaceSeparatedRectEdges<T> &) const noexcept = default;
  };

  template <size_t I, typename T>
  KRYS_NODISCARD decltype(auto) get(const MinimallySerialisingSpaceSeparatedRectEdges<T> &edges) noexcept
  {
    if constexpr (!I)
    {
      return edges.Top();
    }
    else if constexpr (I == 1)
    {
      return edges.Right();
    }
    else if constexpr (I == 2)
    {
      return edges.Bottom();
    }
    else if constexpr (I == 3)
    {
      return edges.Left();
    }
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<MinimallySerialisingSpaceSeparatedRectEdges<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator>
    SerialisationSeparator<MinimallySerialisingSpaceSeparatedRectEdges<T>> = ValueSeparator::Space;

  template <typename T>
  constexpr inline bool SerialisationCoalescing<MinimallySerialisingSpaceSeparatedRectEdges<T>> = true;

#pragma endregion

#pragma region ListOrNone

  /// @brief Wraps a list and enforces the invariant that it is either created with a non-empty value or
  /// `keywords::None`.
  template <typename T>
  struct ListOrNone
  {
    using List = T;
    using const_iterator = typename List::const_iterator;
    using const_reverse_iterator = typename List::const_reverse_iterator;
    using value_type = typename List::value_type;

  protected:
    // An empty list indicates the value `none`. This invariant is ensured
    // with a release assert in the constructor.
    List _value;

  public:
    ListOrNone(List list) : _value {krys::move(list)}
    {
      krys_assert(!_value.empty());
    }

    ListOrNone(keywords::None) : _value {}
    {
    }

    KRYS_NODISCARD const_iterator begin() const noexcept
    {
      return _value.begin();
    }

    KRYS_NODISCARD const_iterator end() const noexcept
    {
      return _value.end();
    }

    KRYS_NODISCARD const_reverse_iterator rbegin() const noexcept
    {
      return _value.rbegin();
    }

    KRYS_NODISCARD const_reverse_iterator rend() const noexcept
    {
      return _value.rend();
    }

    KRYS_NODISCARD const value_type &front() const noexcept
    {
      return _value.front();
    }

    KRYS_NODISCARD const value_type &back() const noexcept
    {
      return _value.back();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return _value.size();
    }

    KRYS_NODISCARD const value_type &operator[](size_t i) const noexcept
    {
      return _value[i];
    }

    bool operator==(const ListOrNone &) const = default;

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return _value.empty();
    }

    KRYS_NODISCARD bool IsList() const noexcept
    {
      return !_value.empty();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(keywords::None {});
      }

      return visitor(_value);
    }
  };

  template <typename T>
  constexpr inline auto TreatAsVariantLike<ListOrNone<T>> = true;

  // Concept to constrain types to only those that derive from `ListOrNone`.
  template <typename T>
  concept ListOrNoneDerived = IsBaseOfTemplate<ListOrNone, T>;

#pragma endregion

#pragma region ListOrDefault

  // Wraps a list and makes it so that when the list is empty, it looks to clients like it has a single
  // "default" item in instead.
  template <typename T, typename Defaulter>
  struct ListOrDefault
  {
    // Special value to construct the empty (e.g. list with just the default value) list.
    struct DefaultValueToken
    {
    };

    constexpr static DefaultValueToken DefaultValue {};

    using List = T;
    using value_type = typename List::value_type;

    // Iterator that iterates a fictitious single item list, [default value], if the underlying list is empty,
    // or the underlying list.
    struct const_iterator
    {
      typename List::const_iterator it;
      bool atEndForDefault;
      const ListOrDefault<List, Defaulter> *owner;

      using iterator_category = std::forward_iterator_tag;
      using value_type = typename List::value_type;
      using difference_type = std::ptrdiff_t;
      using pointer = const value_type *;
      using reference = const value_type &;

      const value_type &operator*() const
      {
        if (owner->IsDefault())
        {
          return owner->defaulter();
        }
        return *it;
      }

      const_iterator &operator++()
      {
        if (owner->IsDefault())
        {
          atEndForDefault = true;
        }
        else
        {
          ++it;
        }
        return *this;
      }

      const_iterator operator++(int)
      {
        auto result = *this;
        ++*this;
        return result;
      }

      bool operator==(const const_iterator &other) const = default;
    };

    ListOrDefault(List &&list, Defaulter &&defaulter = Defaulter()) noexcept
        : Value {krys::move(list)}, defaulter {krys::move(defaulter)}
    {
    }

    ListOrDefault(DefaultValueToken, Defaulter &&defaulter = Defaulter()) noexcept
        : Value {}, defaulter {krys::move(defaulter)}
    {
    }

    const_iterator begin() const noexcept
    {
      return {.it = Value.begin(), .atEndForDefault = !IsDefault(), .owner = this};
    }

    const_iterator end() const noexcept
    {
      return {.it = Value.end(), .atEndForDefault = true, .owner = this};
    }

    size_t size() const noexcept
    {
      return IsDefault() ? 1 : Value.size();
    }

    const value_type &operator[](size_t i) const noexcept
    {
      return IsDefault() ? defaulter() : Value[i];
    }

    bool IsDefault() const noexcept
    {
      return Value.empty();
    }

    bool operator==(const ListOrDefault &) const noexcept = default;

  private:
    friend struct const_iterator;

    List Value;
    KRYS_NO_UNIQUE_ADDRESS Defaulter defaulter;
  };

  template <typename List, typename Defaulter>
  constexpr inline auto TreatAsRangeLike<ListOrDefault<List, Defaulter>> = true;
  template <typename List, typename Defaulter>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<ListOrDefault<List, Defaulter>> =
    SerialisationSeparator<List>;

  // Concept to constrain types to only those that derive from `ListOrDefault`.
  template <typename T>
  concept ListOrDefaultDerived = IsBaseOfTemplate<ListOrDefault, T>;

// Helper to define a range-like conformance for a type that derives from `ListOrDefault`.
#define KRYS_DEFINE_RANGE_LIKE_CONFORMANCE_FOR_LIST_OR_DEFAULT_DERIVED_TYPE(t)                               \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(t)                                                                      \
  template <>                                                                                                \
  constexpr inline ::krys::Maybe<::krys::web::css::ValueSeparator>                                           \
    krys::web::css::SerialisationSeparator<t> = krys::web::css::SerialisationSeparator<typename t::List>;

#pragma endregion

#pragma region ValueOrKeyword

  /// @brief Wraps a `markable` type and enforces the invariant that it is either created with a non-empty
  /// value or the provided keyword.
  template <typename T, typename K, typename Traits = MarkableTraits<T>>
  struct ValueOrKeyword
  {
    using Base = ValueOrKeyword<T, K, Traits>;
    using Value = T;
    using Keyword = K;

  protected:
    constexpr ValueOrKeyword(Maybe<Value> &&maybeValue) : _value {krys::move(maybeValue)}
    {
    }

    Markable<Value, Traits> _value {};

  public:
    constexpr ValueOrKeyword(Keyword) noexcept
    {
    }

    constexpr ValueOrKeyword(Value &&initialValue) noexcept : _value {krys::move(initialValue)}
    {
    }

    KRYS_NODISCARD constexpr bool IsKeyword() const noexcept
    {
      return !_value;
    }

    KRYS_NODISCARD constexpr bool IsValue() const noexcept
    {
      return !!_value;
    }

    KRYS_NODISCARD constexpr Maybe<Value> TryValue() const noexcept
    {
      return _value;
    }

    template <typename U>
    KRYS_NODISCARD constexpr bool HoldsAlternative() const noexcept
    {
      if constexpr (SameType<U, Keyword>)
      {
        return IsKeyword();
      }
      else if constexpr (SameType<U, Value>)
      {
        return IsValue();
      }
    }

    template <typename... F>
    KRYS_NODISCARD constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsKeyword())
      {
        return visitor(Keyword {});
      }

      return visitor(*_value);
    }

    constexpr bool operator==(const ValueOrKeyword &) const noexcept = default;
  };

  template <typename T, typename K, typename Traits>
  constexpr inline auto TreatAsVariantLike<ValueOrKeyword<T, K, Traits>> = true;

  // Concept to constrain types to only those that derive from `ValueOrKeyword`.
  template <typename T>
  concept ValueOrKeywordDerived = IsBaseOfTemplate<ValueOrKeyword, T>;

#pragma endregion

#pragma region SpaceSeparatedEnumSet

  // Wraps an enum set, semantically marking it as serializing as "space separated".
  template <IsEnum T>
  struct SpaceSeparatedEnumSet
  {
    using Container = EnumSet<T>;
    using StorageType = typename Container::StorageType;
    using const_iterator = typename Container::iterator;
    using value_type = T;

    Container Value;

    constexpr SpaceSeparatedEnumSet() noexcept = default;

    constexpr SpaceSeparatedEnumSet(std::initializer_list<T> initializerList) noexcept
        : Value {initializerList}
    {
    }

    constexpr SpaceSeparatedEnumSet(Container &&container) noexcept : Value {krys::move(container)}
    {
    }

    template <std::ranges::input_range TRange>
    constexpr SpaceSeparatedEnumSet(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    KRYS_NODISCARD constexpr static SpaceSeparatedEnumSet FromRaw(StorageType rawValue) noexcept
    {
      return Container::FromRaw(rawValue);
    }

    KRYS_NODISCARD constexpr StorageType ToRaw() const noexcept
    {
      return Value.ToRaw();
    }

    KRYS_NODISCARD constexpr const_iterator begin() const noexcept
    {
      return Value.begin();
    }

    KRYS_NODISCARD constexpr const_iterator end() const noexcept
    {
      return Value.end();
    }

    KRYS_NODISCARD constexpr bool empty() const noexcept
    {
      return Value.empty();
    }

    KRYS_NODISCARD constexpr size_t size() const noexcept
    {
      return Value.size();
    }

    KRYS_NODISCARD constexpr bool contains(T e) const noexcept
    {
      return Value.contains(e);
    }

    KRYS_NODISCARD constexpr bool ContainsAny(Container other) const noexcept
    {
      return Value.ContainsAny(other);
    }

    KRYS_NODISCARD constexpr bool ContainsAll(Container other) const noexcept
    {
      return Value.ContainsAll(other);
    }

    KRYS_NODISCARD constexpr bool ContainsOnly(Container other) const noexcept
    {
      return Value.ContainsOnly(other);
    }

    friend constexpr SpaceSeparatedEnumSet operator&(SpaceSeparatedEnumSet lhs,
                                                     SpaceSeparatedEnumSet rhs) noexcept
    {
      return lhs.Value & rhs.Value;
    }

    friend constexpr SpaceSeparatedEnumSet operator-(SpaceSeparatedEnumSet lhs,
                                                     SpaceSeparatedEnumSet rhs) noexcept
    {
      return lhs.Value - rhs.Value;
    }

    friend constexpr SpaceSeparatedEnumSet operator^(SpaceSeparatedEnumSet lhs,
                                                     SpaceSeparatedEnumSet rhs) noexcept
    {
      return lhs.Value ^ rhs.Value;
    }

    constexpr bool operator==(const SpaceSeparatedEnumSet &) const noexcept = default;
  };

  template <typename T>
  constexpr inline auto TreatAsRangeLike<SpaceSeparatedEnumSet<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedEnumSet<T>> =
    ValueSeparator::Space;

#pragma endregion
}

namespace krys
{
  template <>
  struct MarkableTraits<web::css::CustomIdentifier>
  {
    static bool IsEmptyValue(const web::css::CustomIdentifier &identifier)
    {
      return identifier.Value == null;
    }

    static web::css::CustomIdentifier EmptyValue()
    {
      return {null};
    }
  };

  template <>
  struct FastHash<web::css::CustomIdentifier>
  {
    KRYS_NODISCARD size_t operator()(const web::css::CustomIdentifier &identifier) const noexcept
    {
      return FastHash<web::CSSOMStringAtom> {}(identifier.Value);
    }
  };
}

namespace std
{
  template <krys::web::css::ValueId C, typename T>
  class tuple_size<krys::web::css::FunctionNotation<C, T>> : public std::integral_constant<size_t, 1>
  {
  };

  template <size_t I, krys::web::css::ValueId C, typename T>
  class tuple_element<I, krys::web::css::FunctionNotation<C, T>>
  {
  public:
    using type = T;
  };

  template <typename T, size_t N>
  class tuple_size<krys::web::css::SpaceSeparatedArray<T, N>> : public std::integral_constant<size_t, N>
  {
  };

  template <size_t I, typename T, size_t N>
  class tuple_element<I, krys::web::css::SpaceSeparatedArray<T, N>>
  {
  public:
    using type = T;
  };

  template <typename T, size_t N>
  class tuple_size<krys::web::css::CommaSeparatedArray<T, N>> : public std::integral_constant<size_t, N>
  {
  };

  template <size_t I, typename T, size_t N>
  class tuple_element<I, krys::web::css::CommaSeparatedArray<T, N>>
  {
  public:
    using type = T;
  };

  template <typename... Ts>
  class tuple_size<krys::web::css::SpaceSeparatedTuple<Ts...>>
      : public std::integral_constant<size_t, sizeof...(Ts)>
  {
  };

  template <size_t I, typename... Ts>
  class tuple_element<I, krys::web::css::SpaceSeparatedTuple<Ts...>>
  {
  public:
    using type = tuple_element_t<I, tuple<Ts...>>;
  };

  template <typename... Ts>
  class tuple_size<krys::web::css::CommaSeparatedTuple<Ts...>>
      : public std::integral_constant<size_t, sizeof...(Ts)>
  {
  };

  template <size_t I, typename... Ts>
  class tuple_element<I, krys::web::css::CommaSeparatedTuple<Ts...>>
  {
  public:
    using type = tuple_element_t<I, tuple<Ts...>>;
  };

  template <typename T>
  class tuple_size<krys::web::css::MinimallySerialisingSpaceSeparatedPair<T>>
      : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::MinimallySerialisingSpaceSeparatedPair<T>>
  {
  public:
    using type = T;
  };

  template <typename T>
  class tuple_size<krys::web::css::SpaceSeparatedPoint<T>> : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::SpaceSeparatedPoint<T>>
  {
  public:
    using type = T;
  };

  template <typename T>
  class tuple_size<krys::web::css::SpaceSeparatedSize<T>> : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::SpaceSeparatedSize<T>>
  {
  public:
    using type = T;
  };

  template <typename T>
  class tuple_size<krys::web::css::MinimallySerialisingSpaceSeparatedPoint<T>>
      : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::MinimallySerialisingSpaceSeparatedPoint<T>>
  {
  public:
    using type = T;
  };

  template <typename T>
  class tuple_size<krys::web::css::MinimallySerialisingSpaceSeparatedSize<T>>
      : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::MinimallySerialisingSpaceSeparatedSize<T>>
  {
  public:
    using type = T;
  };

  template <typename T>
  class tuple_size<krys::web::css::SpaceSeparatedRectEdges<T>> : public std::integral_constant<size_t, 4>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::SpaceSeparatedRectEdges<T>>
  {
  public:
    using type = T;
  };

  template <typename T>
  class tuple_size<krys::web::css::CommaSeparatedRectEdges<T>> : public std::integral_constant<size_t, 4>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::CommaSeparatedRectEdges<T>>
  {
  public:
    using type = T;
  };

  template <typename T>
  class tuple_size<krys::web::css::MinimallySerialisingSpaceSeparatedRectEdges<T>>
      : public std::integral_constant<size_t, 4>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::MinimallySerialisingSpaceSeparatedRectEdges<T>>
  {
  public:
    using type = T;
  };
}
