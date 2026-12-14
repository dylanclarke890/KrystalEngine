#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/Keyword.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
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
  // https://drafts.csswg.org/css-values-4/#functional-notations
  template <typename TName, typename T = NoParameters>
  struct Function
  {
    static_assert(PrimitiveKeyword<TName>, "A function's name is a keyword, such as `keywords::Ray`.");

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
}

namespace krys::web::css::traits
{
  /// @brief Its parameters, as a value with one part.
  template <DerivedFromSpecializationOf<specified::Function> T>
  struct Shape<T> : SingleValueTuple<&SpecializationBase<T, specified::Function>::Parameters>
  {
  };

  /// @brief The function's name and then its parameters, which must be all that's in the parentheses.
  template <DerivedFromSpecializationOf<specified::Function> T>
  struct Parse<T>
  {
    using Base = SpecializationBase<T, specified::Function>;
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
  requires TupleLike<T> && DerivedFromSpecializationOf<T, specified::Function>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
    {
      builder.Append(ToString(SpecializationBase<T, specified::Function>::Name), u8'(');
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
