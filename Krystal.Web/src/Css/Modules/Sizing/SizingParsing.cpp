#include "Krystal.Web/Css/Modules/Sizing/SizingParsing.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/ContainIntrinsicSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/MaximumSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/PreferredSize.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ratio.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumePreferredSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::PreferredSize;
    auto size = MetaConsumer<keywords::Auto, keywords::MinContent, keywords::MaxContent, keywords::FitContent,
                             keywords::Stretch, css::specified::LengthPercentage<NonNegativeUnzoomed>>::
      Consume(tokens, state, {},
              {.AnchorSizePolicy = AllowAnchorSize(true), .UnitlessZeroLength = AllowUnitlessZero(true)},
              [](auto value) -> RefPtr<Value>
              { return TypedValue<PreferredSize>::Create(PreferredSize {krys::move(value)}); });
    return size ? *size : nullptr;
  }

  RefPtr<Value> ConsumeMaximumSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::MaximumSize;
    auto size = MetaConsumer<keywords::None, keywords::MinContent, keywords::MaxContent, keywords::FitContent,
                             keywords::Stretch, css::specified::LengthPercentage<NonNegativeUnzoomed>>::
      Consume(tokens, state, {},
              {.AnchorSizePolicy = AllowAnchorSize(true), .UnitlessZeroLength = AllowUnitlessZero(true)},
              [](auto value) -> RefPtr<Value>
              { return TypedValue<MaximumSize>::Create(MaximumSize {krys::move(value)}); });
    return size ? *size : nullptr;
  }

  RefPtr<Value> ConsumeAspectRatio(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    css::specified::AspectRatio aspectRatio;
    while (!tokens.IsAtEnd())
    {
      if (!aspectRatio.Auto && ConsumeIdentRaw<ValueId::Auto>(tokens))
      {
        aspectRatio.Auto = keywords::Auto {};
        continue;
      }
      if (!aspectRatio.Ratio && (aspectRatio.Ratio = ConsumeUnresolvedRatio(tokens, state)))
      {
        continue;
      }
      break;
    }
    if (!aspectRatio.Auto && !aspectRatio.Ratio)
    {
      return nullptr;
    }
    return TypedValue<css::specified::AspectRatio>::Create(krys::move(aspectRatio));
  }

  RefPtr<Value> ConsumeContainIntrinsicSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::ContainIntrinsicSize;
    Maybe<keywords::Auto> autoKeyword;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      autoKeyword = keywords::Auto {};
    }
    auto size =
      MetaConsumer<keywords::None, css::specified::Length<NonNegative, float>>::Consume(tokens, state);
    if (!size)
    {
      return nullptr;
    }
    return TypedValue<ContainIntrinsicSize>::Create(
      ContainIntrinsicSize {.Auto = autoKeyword, .Size = krys::move(*size)});
  }
}
