/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Backgrounds/Computed/BackgroundSize.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::BackgroundSize
    CSSValueConversion<css::computed::BackgroundSize>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    if (auto *pair = DynamicDowncast<css::ValuePair>(value))
    {
      return css::computed::BackgroundSize::LengthSize {
        ConvertCSSValueToStyle<css::computed::BackgroundSizeLength>(state, pair->First()),
        ConvertCSSValueToStyle<css::computed::BackgroundSizeLength>(state, pair->Second()),
      };
    }

    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::keywords::Auto {};
    }

    if (primitiveValue->IsValueId())
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Auto:    return css::keywords::Auto {};
        case css::ValueId::Cover:   return css::keywords::Cover {};
        case css::ValueId::Contain: return css::keywords::Contain {};
        default:                    break;
      }

      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Auto {};
    }

    return ConvertCSSValueToStyle<css::computed::BackgroundSizeLength>(state, *primitiveValue);
  }

  Ref<css::Value> CSSValueCreation<css::computed::BackgroundSize>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::BackgroundSize &value) noexcept
  {
    return krys::SwitchOn(
      value, [&](const css::keywords::Cover &keyword) -> Ref<css::Value>
      { return CreateCSSValue(pool, style, keyword); },
      [&](const css::keywords::Contain &keyword) -> Ref<css::Value>
      { return CreateCSSValue(pool, style, keyword); },
      [&](const css::computed::BackgroundSize::LengthSize &lengthSize) -> Ref<css::Value>
      {
        if (lengthSize.Width().IsAuto() && lengthSize.Height().IsAuto())
        {
          return CreateCSSValue(pool, style, css::keywords::Auto {});
        }

        return CreateCSSValue(pool, style, lengthSize);
      });
  }

  // MARK: - Serialization
  void Serialiser<css::computed::BackgroundSize>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::BackgroundSize &value) noexcept
  {
    krys::SwitchOn(
      value, [&](const css::keywords::Cover &keyword) { Serialise(builder, context, style, keyword); },
      [&](const css::keywords::Contain &keyword) { Serialise(builder, context, style, keyword); },
      [&](const css::computed::BackgroundSize::LengthSize &lengthSize)
      {
        // FIXME: This should probably serialize just the first value if the second is `auto` but this
        // currently causes a WPT test to fail.
        if (lengthSize.Width().IsAuto() && lengthSize.Height().IsAuto())
        {
          Serialise(builder, context, style, css::keywords::Auto {});
        }
        else
        {
          Serialise(builder, context, style, lengthSize);
        }
      });
  }

  // MARK: - Blending
  bool Blending<css::computed::BackgroundSize>::CanBlend(const css::computed::BackgroundSize &a,
                                                         const css::computed::BackgroundSize &b) noexcept
  {
    if (!a.HasSameType(b))
    {
      return false;
    }

    if (!a.IsLengthSize())
    {
      return true;
    }

    return style::CanBlend(a.TryLengthSize()->Width(), b.TryLengthSize()->Width())
           && style::CanBlend(a.TryLengthSize()->Height(), b.TryLengthSize()->Height());
  }

  css::computed::BackgroundSize
    Blending<css::computed::BackgroundSize>::Blend(const css::computed::BackgroundSize &a,
                                                   const css::computed::BackgroundSize &b,
                                                   const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(a.HasSameType(b));

    if (!a.IsLengthSize())
    {
      return context.Progress ? b : a;
    }

    return css::computed::BackgroundSize::LengthSize {
      style::Blend(a.TryLengthSize()->Width(), b.TryLengthSize()->Width(), context),
      style::Blend(a.TryLengthSize()->Height(), b.TryLengthSize()->Height(), context),
    };
  }
}
