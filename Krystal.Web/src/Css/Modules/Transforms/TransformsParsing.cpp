/*
// Copyright (C) 2016-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Rotate.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Scale.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Translate.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Percentage.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::parse_property
{
  namespace
  {
    using css::specified::ScaleFactor;

    /// @brief Consumes a @p T, with percentages of scale factors resolved to numbers.
    template <typename T>
    KRYS_NODISCARD Maybe<T> ConsumeTransformArgument(TokenRange &args, PropertyParserState &state) noexcept
    {
      if constexpr (SameType<T, ScaleFactor>)
      {
        auto factor =
          MetaConsumer<css::specified::Number<>, css::specified::Percentage<>>::Consume(args, state);
        if (!factor)
        {
          return null;
        }
        if (const auto *percentage = std::get_if<css::specified::Percentage<>>(&*factor))
        {
          if (auto raw = percentage->GetRaw())
          {
            return ScaleFactor {css::specified::Number<>::Raw {raw->Value / 100.0}};
          }
        }
        return ScaleFactor {krys::move(*factor)};
      }
      else
      {
        return MetaConsumer<T>::Consume(args, state, AllowedSymbols {},
                                        PropertyParserOptions {.UnitlessZeroAngle = AllowUnitlessZero::Yes});
      }
    }

    /// @brief Consumes a transform function's arguments: one, or several separated by commas.
    template <typename T>
    struct TransformArguments
    {
      KRYS_NODISCARD static Maybe<T> Consume(TokenRange &args, PropertyParserState &state) noexcept
      {
        return ConsumeTransformArgument<T>(args, state);
      }
    };

    template <typename... Ts>
    struct TransformArguments<Variant<Ts...>>
    {
      KRYS_NODISCARD static Maybe<Variant<Ts...>> Consume(TokenRange &args,
                                                          PropertyParserState &state) noexcept
      {
        return MetaConsumer<Ts...>::Consume(args, state);
      }
    };

    template <typename T, size_t N>
    struct TransformArguments<CommaSeparatedArray<T, N>>
    {
      KRYS_NODISCARD static Maybe<CommaSeparatedArray<T, N>> Consume(TokenRange &args,
                                                                     PropertyParserState &state) noexcept
      {
        SmallList<T, N> arguments;
        for (size_t i = 0uz; i < N; ++i)
        {
          if (i && !ConsumeComma(args))
          {
            return null;
          }
          auto argument = ConsumeTransformArgument<T>(args, state);
          if (!argument)
          {
            return null;
          }
          arguments.push_back(krys::move(*argument));
        }
        return [&]<size_t... Is>(std::index_sequence<Is...>)
        {
          return CommaSeparatedArray<T, N> {krys::move(arguments[Is])...};
        }(std::make_index_sequence<N> {});
      }
    };

    /// @brief Arguments of different types, of which the last may be a `Maybe`.
    template <typename... Ts>
    struct TransformArguments<CommaSeparatedTuple<Ts...>>
    {
      KRYS_NODISCARD static Maybe<CommaSeparatedTuple<Ts...>> Consume(TokenRange &args,
                                                                      PropertyParserState &state) noexcept
      {
        std::tuple<Maybe<Ts>...> arguments;
        bool isFirst = true;
        auto consume = [&]<typename T>(Maybe<T> &argument)
        {
          bool hasNext = std::exchange(isFirst, false) || ConsumeComma(args);
          if constexpr (OptionalLike<T>)
          {
            if (!hasNext)
            {
              argument.emplace();
              return true;
            }
            if (auto value = ConsumeTransformArgument<typename T::value_type>(args, state))
            {
              argument.emplace(krys::move(*value));
            }
          }
          else if (hasNext)
          {
            argument = ConsumeTransformArgument<T>(args, state);
          }
          return argument.has_value();
        };
        bool consumedAll =
          std::apply([&](auto &...argument) { return (consume(argument) && ...); }, arguments);
        if (!consumedAll)
        {
          return null;
        }
        return std::apply([](auto &...argument) -> CommaSeparatedTuple<Ts...>
                          { return std::tuple<Ts...> {krys::move(*argument)...}; }, arguments);
      }
    };

    template <typename... TFunctions>
    KRYS_NODISCARD Maybe<css::specified::TransformFunction>
      ConsumeTransformFunctionNamed(ValueId name, TokenRange &args, PropertyParserState &state,
                                    std::type_identity<Variant<TFunctions...>>) noexcept
    {
      Maybe<css::specified::TransformFunction> result;
      auto tryFunction = [&]<typename TFunction>(std::type_identity<TFunction>)
      {
        if (name != TFunction::Name)
        {
          return false;
        }
        using Parameters = decltype(TFunction::Parameters);
        if (auto parameters = TransformArguments<Parameters>::Consume(args, state))
        {
          result = TFunction {.Parameters = krys::move(*parameters)};
        }
        return true;
      };
      (void)(tryFunction(std::type_identity<TFunctions> {}) || ...);
      return result;
    }

    KRYS_NODISCARD Maybe<css::specified::TransformFunction>
      ConsumeTransformFunctionRaw(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      if (tokens.Peek().Type() != TokenType::Function)
      {
        return null;
      }
      auto name = tokens.Peek().FunctionId();
      auto rangeCopy = tokens;
      auto args = ConsumeFunction(rangeCopy);
      auto function = ConsumeTransformFunctionNamed(name, args, state,
                                                    std::type_identity<css::specified::TransformFunction> {});
      if (!function || !args.IsAtEnd())
      {
        return null;
      }
      // A second argument of 0 is the same as none.
      if (auto *translate = std::get_if<css::specified::TranslateFunction>(&*function))
      {
        auto &y = std::get<1>(translate->Parameters.Value);
        if (y && y->IsKnownZero())
        {
          y = null;
        }
      }
      tokens = rangeCopy;
      return function;
    }

    KRYS_NODISCARD Maybe<css::specified::TransformList>
      ConsumeTransformListRaw(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      css::specified::TransformList list;
      while (auto function = ConsumeTransformFunctionRaw(tokens, state))
      {
        list.Value.push_back(krys::move(*function));
      }
      return list.empty() ? null : Maybe<css::specified::TransformList> {krys::move(list)};
    }
  }

  RefPtr<Value> ConsumeTransformFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto function = ConsumeTransformFunctionRaw(tokens, state);
    return function ? TypedValue<css::specified::TransformFunction>::Create(krys::move(*function))
                    : RefPtr<Value> {};
  }

  RefPtr<Value> ConsumeTransformList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto list = ConsumeTransformListRaw(tokens, state);
    return list ? TypedValue<css::specified::TransformList>::Create(krys::move(*list)) : RefPtr<Value> {};
  }

  RefPtr<Value> ConsumeTransform(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // none | <transform-list>
    // https://drafts.csswg.org/css-transforms-1/#propdef-transform

    using css::specified::Transform;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<Transform>::Create(Transform {keywords::None {}});
    }
    auto list = ConsumeTransformListRaw(tokens, state);
    return list ? TypedValue<Transform>::Create(Transform {krys::move(*list)}) : RefPtr<Value> {};
  }

  RefPtr<Value> ConsumeTranslate(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#propdef-translate
    // none | <length-percentage> [ <length-percentage> <length>? ]?

    using css::specified::Translate;
    auto create = [](Translate value) -> RefPtr<Value>
    {
      return TypedValue<Translate>::Create(krys::move(value));
    };
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return create(keywords::None {});
    }

    // The translate property accepts 1-3 values, each specifying a translation against one axis, in the order
    // X, Y, then Z. If only one or two values are given, this specifies a 2d translation, equivalent to the
    // translate() function. If the second value is missing, it defaults to 0px. If three values are given,
    // this specifies a 3d translation, equivalent to the translate3d() function.

    using LengthPercentage = css::specified::LengthPercentage<>;
    auto x = MetaConsumer<LengthPercentage>::Consume(tokens, state);
    if (!x)
    {
      return nullptr;
    }
    if (tokens.IsAtEnd())
    {
      return create(krys::move(*x));
    }

    auto y = MetaConsumer<LengthPercentage>::Consume(tokens, state);
    if (!y)
    {
      return nullptr;
    }
    // A zero z is left out, then a zero y, except for 0%, which the specification keeps.
    auto yRaw = y->GetRaw();
    bool yIsZero = yRaw && yRaw->Value == 0 && yRaw->Unit != LengthPercentageUnit::Percentage;
    if (!tokens.IsAtEnd())
    {
      auto z = MetaConsumer<css::specified::Length<>>::Consume(tokens, state);
      if (!z)
      {
        return nullptr;
      }
      if (!z->IsKnownZero())
      {
        return create(SpaceSeparatedTuple<LengthPercentage, LengthPercentage, css::specified::Length<>> {
          krys::move(*x), krys::move(*y), krys::move(*z)});
      }
    }
    if (yIsZero)
    {
      return create(krys::move(*x));
    }
    return create(SpaceSeparatedTuple<LengthPercentage, LengthPercentage> {krys::move(*x), krys::move(*y)});
  }

  RefPtr<Value> ConsumeRotate(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#propdef-rotate
    // none | <angle> | [ x | y | z | <number>{3} ] && <angle>

    using css::specified::Rotate;
    auto create = [](Rotate value) -> RefPtr<Value>
    {
      return TypedValue<Rotate>::Create(krys::move(value));
    };
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return create(keywords::None {});
    }

    // The rotate property accepts an angle to rotate an element, and optionally an axis to rotate it around.
    //
    // If the axis is omitted, this specifies a 2d rotation, equivalent to the rotate() function.
    //
    // Otherwise, it specifies a 3d rotation: if x, y, or z is given, it specifies a rotation around that
    // axis, equivalent to the rotateX()/etc 3d transform functions. Alternately, the axis can be specified
    // explicitly by giving three numbers representing the x, y, and z components of an origin-centered
    // vector, equivalent to the rotate3d() function.

    using Number = css::specified::Number<>;
    using Angle = css::specified::Angle<>;
    Maybe<ValueId> axis;
    SmallList<Number, 3> vector;
    auto consumeAxis = [&]
    {
      axis = ConsumeIdentRaw<ValueId::X, ValueId::Y, ValueId::Z>(tokens);
      if (axis)
      {
        return true;
      }
      while (vector.size() < 3uz)
      {
        auto number = MetaConsumer<Number>::Consume(tokens, state);
        if (!number)
        {
          // None, or too few.
          return vector.empty();
        }
        vector.push_back(krys::move(*number));
      }
      return true;
    };

    if (!consumeAxis())
    {
      return nullptr;
    }
    auto angle = MetaConsumer<Angle>::Consume(tokens, state);
    if (!angle)
    {
      return nullptr;
    }
    if (!axis && vector.empty() && !tokens.IsAtEnd() && !consumeAxis())
    {
      return nullptr;
    }

    // An axis vector along one axis is the same as its keyword, and one along z is the same as no axis.
    if (!vector.empty())
    {
      auto isAlong = [&](size_t index)
      {
        for (size_t i = 0uz; i < 3uz; ++i)
        {
          if (i == index ? !vector[i].IsKnownNotZero() : !vector[i].IsKnownZero())
          {
            return false;
          }
        }
        return true;
      };
      if (isAlong(0uz))
      {
        axis = ValueId::X;
      }
      else if (isAlong(1uz))
      {
        axis = ValueId::Y;
      }
      else if (!isAlong(2uz))
      {
        return create(SpaceSeparatedTuple<Number, Number, Number, Angle> {
          krys::move(vector[0]), krys::move(vector[1]), krys::move(vector[2]), krys::move(*angle)});
      }
    }
    if (axis == ValueId::X)
    {
      return create(SpaceSeparatedTuple<keywords::X, Angle> {keywords::X {}, krys::move(*angle)});
    }
    if (axis == ValueId::Y)
    {
      return create(SpaceSeparatedTuple<keywords::Y, Angle> {keywords::Y {}, krys::move(*angle)});
    }
    return create(krys::move(*angle));
  }

  RefPtr<Value> ConsumeScale(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#propdef-scale
    // none | [ <number> | <percentage> ]{1,3}

    using css::specified::Scale;
    auto create = [](Scale value) -> RefPtr<Value>
    {
      return TypedValue<Scale>::Create(krys::move(value));
    };
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return create(keywords::None {});
    }

    // The scale property accepts 1-3 values, each specifying a scale along one axis, in order X, Y, then Z.
    //
    // If only the X value is given, the Y value defaults to the same value.
    //
    // If one or two values are given, this specifies a 2d scaling, equivalent to the scale() function.
    // If three values are given, this specifies a 3d scaling, equivalent to the scale3d() function.

    auto x = ConsumeTransformArgument<ScaleFactor>(tokens, state);
    if (!x)
    {
      return nullptr;
    }
    if (tokens.IsAtEnd())
    {
      return create(krys::move(*x));
    }

    auto y = ConsumeTransformArgument<ScaleFactor>(tokens, state);
    if (!y)
    {
      return nullptr;
    }
    auto knownNumber = [](const ScaleFactor &factor)
    {
      return krys::SwitchOn(
        factor,
        [](const css::specified::Number<> &number) -> Maybe<double>
        {
          auto raw = number.GetRaw();
          return raw ? Maybe<double> {raw->Value} : null;
        },
        [](const css::specified::Percentage<> &) -> Maybe<double> { return null; });
    };
    if (!tokens.IsAtEnd())
    {
      auto z = ConsumeTransformArgument<ScaleFactor>(tokens, state);
      if (!z)
      {
        return nullptr;
      }
      if (knownNumber(*z) != 1.0)
      {
        return create(SpaceSeparatedTuple<ScaleFactor, ScaleFactor, ScaleFactor> {
          krys::move(*x), krys::move(*y), krys::move(*z)});
      }
    }
    if (auto known = knownNumber(*x); known && known == knownNumber(*y))
    {
      return create(krys::move(*x));
    }
    return create(SpaceSeparatedTuple<ScaleFactor, ScaleFactor> {krys::move(*x), krys::move(*y)});
  }

  Maybe<css::computed::Transform> ParseTransformRaw(const CSSOMString &string,
                                                    const ParserContext &context) noexcept
  {
    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto range = tokenizer.Tokens();

    // Handle leading whitespace.
    range.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto parsedValue = ConsumeTransform(range, state);
    if (!parsedValue)
    {
      return null;
    }

    // Handle trailing whitespace.
    range.DiscardWhitespace();

    if (!range.IsAtEnd())
    {
      return null;
    }

    auto dummyStyle = RenderStyle::Create();
    auto dummyState = CreateUnique<style::BuilderState>(dummyStyle);

    if (!parsedValue->CanResolveDependenciesWith(dummyState->CssToLengthConversionData()))
    {
      return null;
    }

    return style::ConvertCSSValueToStyle<css::computed::Transform>(*dummyState, *parsedValue);
  }

  bool ConsumeTransformOriginShorthand(TokenRange &tokens, PropertyParserState &state,
                                       const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    if (auto position = ConsumeOneOrTwoComponentPositionUnresolved(tokens, state))
    {
      tokens.DiscardWhitespace();

      bool atEnd = tokens.IsAtEnd();
      auto resultZ = ConsumePrimitiveLength(tokens, state);
      if ((!resultZ && !atEnd) || !tokens.IsAtEnd())
      {
        return false;
      }

      auto [positionX, positionY] = Split(krys::move(*position));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::TransformOriginX,
        TypedValue<css::specified::PositionX>::Create(krys::move(positionX)));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::TransformOriginY,
        TypedValue<css::specified::PositionY>::Create(krys::move(positionY)));
      result.AddPropertyForCurrentShorthand(state, PropertyId::TransformOriginZ, resultZ);

      return true;
    }

    return false;
  }

  bool ConsumePerspectiveOriginShorthand(TokenRange &tokens, PropertyParserState &state,
                                         const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    if (auto position = ConsumePositionUnresolved(tokens, state))
    {
      auto [positionX, positionY] = Split(krys::move(*position));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::PerspectiveOriginX,
        TypedValue<css::specified::PositionX>::Create(krys::move(positionX)));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::PerspectiveOriginY,
        TypedValue<css::specified::PositionY>::Create(krys::move(positionY)));
      return true;
    }

    return false;
  }
}
