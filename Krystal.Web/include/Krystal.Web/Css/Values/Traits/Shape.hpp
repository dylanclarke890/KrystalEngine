#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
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
    /// @brief Not given by `traits::Shape`: the older `TreatAs*Like` flags and the standard tuple traits
    /// apply.
    Undeclared,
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

  namespace traits
  {
    /// @brief How the generic traits (parsing, serialisation, conversion, blending) handle a @p T. A type
    /// says so by specialising it with one of the shapes below:
    ///
    /// template <>
    /// struct Shape<specified::AlignContent> : SingleValueTuple<&specified::AlignContent::Value>
    /// {
    /// };
    template <typename T>
    struct Shape
    {
      constexpr static auto Kind = ShapeKind::Undeclared;
    };

    /// @brief A value made of the members @p Ms, in the order of its grammar.
    template <auto... Ms>
    requires(sizeof...(Ms) > 0uz && (IsMemberObjectPointer<decltype(Ms)> && ...))
    struct TupleShape
    {
      constexpr static auto Kind = ShapeKind::Tuple;
      constexpr static size_t Size = sizeof...(Ms);

      template <size_t I, typename T>
      KRYS_NODISCARD constexpr static const auto &Get(const T &value) noexcept
      {
        return value.*std::get<I>(Tuple {Ms...});
      }
    };

    /// @brief A value that wraps the member @p M.
    template <auto M>
    struct SingleValueTuple : TupleShape<M>
    {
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

  /// @brief How the generic traits handle @p T, as `traits::Shape` gives it.
  template <typename T>
  constexpr inline ShapeKind ShapeOf = traits::Shape<remove_cvref_t<T>>::Kind;

  /// @brief How many parts the tuple-like @p T has.
  template <typename T>
  KRYS_NODISCARD consteval size_t PartCountOf() noexcept
  {
    if constexpr (ShapeOf<T> == ShapeKind::Tuple)
    {
      return traits::Shape<remove_cvref_t<T>>::Size;
    }
    else
    {
      return std::tuple_size_v<remove_cvref_t<T>>;
    }
  }

  template <typename T>
  constexpr inline size_t PartCount = PartCountOf<T>();

  /// @brief Part @p I of the tuple-like @p value.
  template <size_t I, typename T>
  KRYS_NODISCARD constexpr decltype(auto) GetPart(const T &value) noexcept
  {
    if constexpr (ShapeOf<T> == ShapeKind::Tuple)
    {
      return traits::Shape<T>::template Get<I>(value);
    }
    else
    {
      using std::get;
      return get<I>(value);
    }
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
}
