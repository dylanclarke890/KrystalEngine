/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Properties/Consumers/Background.hpp"
#include "Krystal.Web/Css/Calc/TreeParser.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Ident.hpp"
#include "Krystal.Web/Css/Properties/Consumers/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/MetaConsumer.hpp"
#include "Krystal.Web/Css/Properties/Consumers/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Properties/Consumers/Primitives.hpp"
#include "Krystal.Web/Css/Properties/Consumers/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/BackgroundRepeatValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"

namespace krys::web::css::parse_property
{
  // MARK: - Background Size

  template <PropertyId property>
  KRYS_NODISCARD static RefPtr<Value> ConsumeBackgroundSize(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    // <bg-size> = [ <length-percentage [0,∞]> | auto ]{1,2} | cover | contain
    // https://drafts.csswg.org/css-backgrounds/#propdef-background-size

    if (IdentMatches<ValueId::Contain, ValueId::Cover>(tokens.Peek().ValueId()))
    {
      return ConsumeIdent(tokens);
    }

    bool shouldCoalesce = true;
    RefPtr<PrimitiveValue> horizontal = ConsumeIdent<ValueId::Auto>(tokens);
    if (!horizontal)
    {
      horizontal = PrimitiveValueResolver<LengthPercentage<NonNegative>>::ConsumeAndResolve(tokens, state);

      if (!horizontal)
      {
        return nullptr;
      }
      shouldCoalesce = false;
    }

    RefPtr<PrimitiveValue> vertical;
    if (!tokens.IsAtEnd())
    {
      vertical = ConsumeIdent<ValueId::Auto>(tokens);
      if (!vertical)
      {
        vertical = PrimitiveValueResolver<LengthPercentage<NonNegative>>::ConsumeAndResolve(tokens, state);
      }
    }
    if (!vertical)
    {
      if constexpr (property == PropertyId::BackgroundSize)
      {
        vertical = PrimitiveValue::Create(ValueId::Auto);
      }
      else if constexpr (property == PropertyId::MaskSize)
      {
        return horizontal;
      }
    }

    if (shouldCoalesce)
    {
      return ValuePair::Create(krys::move(horizontal), krys::move(vertical));
    }

    return ValuePair::CreateNonCoalescing(krys::move(horizontal), krys::move(vertical));
  }

  RefPtr<Value> ConsumeSingleBackgroundSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <single-background-size> = <bg-size>
    // https://drafts.csswg.org/css-backgrounds/#background-size

    return ConsumeBackgroundSize<PropertyId::BackgroundSize>(tokens, state);
  }

  RefPtr<Value> ConsumeSingleMaskSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <single-mask-size> = <bg-size>
    // https://drafts.csswg.org/css-masking-1/#the-mask-size

    return ConsumeBackgroundSize<PropertyId::MaskSize>(tokens, state);
  }

  // MARK: - Background Repeat

  RefPtr<Value> ConsumeRepeatStyle(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <repeat-style> = repeat-x | repeat-y | [repeat | space | round | no-repeat]{1,2}
    // https://drafts.csswg.org/css-backgrounds/#typedef-repeat-style

    if (ConsumeIdentRaw<ValueId::RepeatX>(tokens))
    {
      return BackgroundRepeatValue::Create(ValueId::Repeat, ValueId::NoRepeat);
    }

    if (ConsumeIdentRaw<ValueId::RepeatY>(tokens))
    {
      return BackgroundRepeatValue::Create(ValueId::NoRepeat, ValueId::Repeat);
    }

    auto value1 = ConsumeIdentRaw<ValueId::Repeat, ValueId::NoRepeat, ValueId::Round, ValueId::Space>(tokens);
    if (!value1)
    {
      return nullptr;
    }

    auto value2 = ConsumeIdentRaw<ValueId::Repeat, ValueId::NoRepeat, ValueId::Round, ValueId::Space>(tokens);
    if (!value2)
    {
      value2 = value1;
    }

    return BackgroundRepeatValue::Create(*value1, *value2);
  }
}
