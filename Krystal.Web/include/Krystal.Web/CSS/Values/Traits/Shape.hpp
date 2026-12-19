#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace krys::web::css
{
  /// @brief How the generic traits handle a value.
  enum class ShapeKind : uint8
  {
    /// @brief Part by part, with a fixed number of parts.
    Tuple,
    /// @brief As the one of its alternatives that it holds.
    Variant,
    /// @brief Element by element.
    Range,
  };

  consteval ShapeKind MaxEnumValue(ShapeKind) noexcept
  {
    return ShapeKind::Range;
  }

  namespace detail
  {
    /// @brief The @p I-th of @p Ms, picked without instantiating a tuple of them.
    template <size_t I, auto M, auto... Ms>
    constexpr inline auto NthValue = NthValue<I - 1uz, Ms...>;

    template <auto M, auto... Ms>
    constexpr inline auto NthValue<0uz, M, Ms...> = M;
  }

  namespace traits
  {
    /// @brief How the generic traits (parsing, serialisation, conversion, blending) handle a @p T. A type
    /// says so by specialising it with one of the shapes below; one that doesn't has none of them:
    ///
    /// template <>
    /// struct Shape<specified::AlignContent> : TupleShape<&specified::AlignContent::Value>
    /// {
    /// };
    template <typename T>
    struct Shape
    {
    };

    /// @brief A value made of the members @p Ms, in the order of its grammar. Each is a data member or an
    /// accessor that takes no arguments, such as `&XAndY<T>::x`.
    template <auto... Ms>
    requires(sizeof...(Ms) > 0uz && (IsMemberPointer<decltype(Ms)> && ...))
    struct TupleShape
    {
      constexpr static auto Kind = ShapeKind::Tuple;

      constexpr static size_t Size = sizeof...(Ms);

      template <size_t I, typename T>
      KRYS_NODISCARD constexpr static decltype(auto) Get(const T &value) noexcept
      {
        constexpr auto member = detail::NthValue<I, Ms...>;
        if constexpr (IsMemberObjectPointer<decltype(member)>)
        {
          return (value.*member);
        }
        else
        {
          return (value.*member)();
        }
      }
    };

    /// @brief A value of @p N parts reached with `get<I>`, as a standard tuple's are.
    template <size_t N>
    struct StandardTupleShape
    {
      constexpr static auto Kind = ShapeKind::Tuple;

      constexpr static size_t Size = N;

      template <size_t I, typename T>
      KRYS_NODISCARD constexpr static decltype(auto) Get(const T &value) noexcept
      {
        using std::get;
        return get<I>(value);
      }
    };

    /// @brief A value handled as the one of its alternatives that it holds, with `krys::SwitchOn`.
    struct VariantShape
    {
      constexpr static auto Kind = ShapeKind::Variant;
    };

    /// @brief A value handled element by element, as a range.
    struct RangeShape
    {
      constexpr static auto Kind = ShapeKind::Range;
    };
  }

  /// @brief Whether `traits::Shape` says the generic traits handle @p T as @p K.
  template <typename T, ShapeKind K>
  concept HasShapeKind = requires { requires traits::Shape<remove_cvref_t<T>>::Kind == K; };

  /// @brief How many parts the tuple-like @p T has.
  template <typename T>
  requires HasShapeKind<T, ShapeKind::Tuple>
  constexpr inline size_t PartCount = traits::Shape<remove_cvref_t<T>>::Size;

  /// @brief Part @p I of the tuple-like @p value.
  template <size_t I, typename T>
  KRYS_NODISCARD constexpr decltype(auto) GetPart(const T &value) noexcept
  {
    return traits::Shape<T>::template Get<I>(value);
  }

  /// @brief The type of part @p I of the tuple-like @p T.
  template <size_t I, typename T>
  using PartType = remove_cvref_t<decltype(GetPart<I>(std::declval<const T &>()))>;

  /// @brief Calls @p functor with every part of the tuple-like @p value.
  template <typename F, typename T>
  constexpr decltype(auto) ApplyToParts(F &&functor, const T &value) noexcept
  {
    return [&]<size_t... I>(std::index_sequence<I...>) -> decltype(auto)
    {
      return std::forward<F>(functor)(GetPart<I>(value)...);
    }(std::make_index_sequence<PartCount<T>> {});
  }

  namespace traits
  {
    /// @brief A value whose parts are those of the tuple-like @p T it wraps, which `*` reaches.
    template <typename T>
    struct WrappedTupleShape
    {
      constexpr static auto Kind = ShapeKind::Tuple;

      constexpr static size_t Size = PartCount<T>;

      template <size_t I, typename U>
      KRYS_NODISCARD constexpr static decltype(auto) Get(const U &value) noexcept
      {
        return GetPart<I>(*value);
      }
    };
  }
}
