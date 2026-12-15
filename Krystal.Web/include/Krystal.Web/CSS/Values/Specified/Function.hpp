#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Keywords/Keyword.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Concepts.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"
#include <utility>

namespace krys::web::css::specified
{
  /// @brief The parameters of a function that takes none.
  struct NoParameters
  {
    KRYS_NODISCARD constexpr bool operator==(const NoParameters &) const noexcept = default;
  };

  /// @brief The function named @p TName, with its parameters @p T: `name( <parameters> )`. Optional
  /// parameters (a `Maybe` or `Markable`) can be left out, `name( <parameters>? )`, and a function without
  /// parameters leaves @p T out, `name()`. A function value is a strong type derived from it: `struct X :
  /// Function<keywords::X, ...> {};`.
  /// @see https://drafts.csswg.org/css-values-4/#functional-notations
  template <PrimitiveKeyword TName, typename T = NoParameters>
  struct Function
  {
    constexpr static auto Name = TName::Value;

    T Parameters;

    KRYS_NODISCARD constexpr const T &operator*() const noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr const T *operator->() const noexcept
    {
      return &Parameters;
    }

    KRYS_NODISCARD constexpr bool operator==(const Function &) const noexcept = default;
  };

  /// @brief The `Function` a value is, or derives from.
  struct FunctionBaseOf
  {
    template <typename TName, typename T>
    KRYS_NODISCARD constexpr const Function<TName, T> &
      operator()(const Function<TName, T> &value) const noexcept
    {
      return value;
    }
  };

  /// @brief A `Function`, or a type derived from one.
  template <typename T>
  concept FunctionOrDerived = HasDeducibleBase<T, FunctionBaseOf>;

  /// @brief The `Function` that @p T is, or derives from.
  template <FunctionOrDerived T>
  using FunctionBase = DeducedBase<T, FunctionBaseOf>;
}

namespace krys::web::css::traits
{
  /// @brief Its parameters, as a value with one part.
  template <specified::FunctionOrDerived T>
  struct Shape<T> : TupleShape<&specified::FunctionBase<T>::Parameters>
  {
  };

  /// @brief The function's name and then its parameters, which must be all that's in the parentheses.
  template <specified::FunctionOrDerived T>
  struct Parse<T>
  {
    using Base = specified::FunctionBase<T>;
    using Parameters = decltype(Base::Parameters);

    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &options) noexcept
    {
      if (tokens.Peek().FunctionId() != Base::Name)
      {
        return null;
      }

      auto copy = tokens;
      auto args = parse_property::ConsumeFunction(copy);
      Maybe<Parameters> parameters;
      if constexpr (OptionalLike<Parameters>)
      {
        if (args.IsAtEnd())
        {
          parameters = Parameters {};
        }
        else if (auto value = css::Parse<OptionalValueType<Parameters>>(args, state, options))
        {
          parameters = Parameters {krys::move(*value)};
        }
      }
      else
      {
        parameters = css::Parse<Parameters>(args, state, options);
      }
      if (!parameters || !args.IsAtEnd())
      {
        return null;
      }

      tokens = copy;
      if constexpr (SameType<T, Base>)
      {
        return T {krys::move(*parameters)};
      }
      else
      {
        return T {Base {krys::move(*parameters)}};
      }
    }
  };

  template <typename T>
  requires TupleLike<T> && specified::FunctionOrDerived<T>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
    {
      builder.Append(ToString(specified::FunctionBase<T>::Name), u8'(');
      css::Serialise(builder, value.Parameters, std::forward<TContext>(context)...);
      builder.Append(u8')');
    }
  };

  /// @brief Nothing: the function's parentheses are empty.
  template <>
  struct Parse<specified::NoParameters>
  {
    KRYS_NODISCARD constexpr Maybe<specified::NoParameters> operator()(TokenRange &, PropertyParserState &,
                                                                       const NumberParsingOptions &) noexcept
    {
      return specified::NoParameters {};
    }
  };

  template <>
  struct Serialise<specified::NoParameters>
  {
    constexpr void operator()(StringBuilder &, const specified::NoParameters &) noexcept
    {
    }
  };

  template <>
  struct CollectDependencies<specified::NoParameters>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::NoParameters &) noexcept
    {
    }
  };
}
