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
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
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
  namespace
  {
    KRYS_NODISCARD css::computed::BackgroundSizeLength
      ComputedBackgroundSizeLength(const css::specified::BackgroundSizeLength &length,
                                   const BuilderState &state) noexcept
    {
      return krys::SwitchOn(
        length,
        [](css::keywords::Auto) -> css::computed::BackgroundSizeLength { return css::keywords::Auto {}; },
        [&](const css::specified::LengthPercentage<css::NonNegative> &lengthPercentage)
          -> css::computed::BackgroundSizeLength { return {ConvertToStyle(lengthPercentage, state)}; });
    }

    KRYS_NODISCARD css::specified::BackgroundSizeLength
      SpecifiedBackgroundSizeLength(const css::computed::BackgroundSizeLength &length,
                                    const RenderStyle &style) noexcept
    {
      if (auto lengthPercentage = length.TrySpecified())
      {
        return ConvertToCSS(*lengthPercentage, style);
      }
      return css::keywords::Auto {};
    }
  }

  // MARK: - Conversion
  css::computed::BackgroundSize
    CSSValueConversion<css::computed::BackgroundSize>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    const auto *size = RequiredDowncast<css::TypedValue<css::specified::BackgroundSize>>(state, value);
    if (!size)
    {
      return css::keywords::Auto {};
    }
    return krys::SwitchOn(
      size->Get().Value,
      [](css::keywords::Cover) -> css::computed::BackgroundSize { return css::keywords::Cover {}; },
      [](css::keywords::Contain) -> css::computed::BackgroundSize { return css::keywords::Contain {}; },
      [&](const css::specified::BackgroundSizeLengths &lengths) -> css::computed::BackgroundSize
      {
        auto height = lengths.Height ? ComputedBackgroundSizeLength(*lengths.Height, state)
                                     : css::computed::BackgroundSizeLength {css::keywords::Auto {}};
        return css::computed::BackgroundSize::LengthSize {ComputedBackgroundSizeLength(lengths.Width, state),
                                                          krys::move(height)};
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::BackgroundSize>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::BackgroundSize &value) noexcept
  {
    using css::specified::BackgroundSize;
    return krys::SwitchOn(
      value, [](const css::keywords::Cover &) -> Ref<css::Value>
      { return css::TypedValue<BackgroundSize>::Create(BackgroundSize {css::keywords::Cover {}}); },
      [](const css::keywords::Contain &) -> Ref<css::Value>
      { return css::TypedValue<BackgroundSize>::Create(BackgroundSize {css::keywords::Contain {}}); },
      [&](const css::computed::BackgroundSize::LengthSize &lengthSize) -> Ref<css::Value>
      {
        css::specified::BackgroundSizeLengths lengths {
          .Width = SpecifiedBackgroundSizeLength(lengthSize.Width(), style)};
        if (!lengthSize.Width().IsAuto() || !lengthSize.Height().IsAuto())
        {
          lengths.Height = SpecifiedBackgroundSizeLength(lengthSize.Height(), style);
        }
        return css::TypedValue<BackgroundSize>::Create(BackgroundSize {krys::move(lengths)});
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
