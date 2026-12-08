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

#include "Krystal.Web/Css/Backgrounds/Computed/BackgroundSize.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style
{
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

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD computed::BackgroundSizeLength
      ComputedBackgroundSizeLength(const specified::BackgroundSizeLength &length,
                                   const style::BuilderState &state) noexcept
    {
      return krys::SwitchOn(
        length, [](keywords::Auto) -> computed::BackgroundSizeLength { return keywords::Auto {}; },
        [&](
          const specified::LengthPercentage<NonNegative> &lengthPercentage) -> computed::BackgroundSizeLength
        { return {ConvertToComputed(lengthPercentage, state)}; });
    }

    KRYS_NODISCARD specified::BackgroundSizeLength
      SpecifiedBackgroundSizeLength(const computed::BackgroundSizeLength &length,
                                    const RenderStyle &style) noexcept
    {
      if (auto lengthPercentage = length.TrySpecified())
      {
        return ConvertToSpecified(*lengthPercentage, style);
      }
      return keywords::Auto {};
    }
  }

  computed::BackgroundSize
    ToComputed<computed::BackgroundSize>::operator()(const specified::BackgroundSize &value,
                                                     const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::Cover) -> computed::BackgroundSize { return keywords::Cover {}; },
      [](keywords::Contain) -> computed::BackgroundSize { return keywords::Contain {}; },
      [&](const specified::BackgroundSizeLengths &lengths) -> computed::BackgroundSize
      {
        auto height = lengths.Height ? ComputedBackgroundSizeLength(*lengths.Height, state)
                                     : computed::BackgroundSizeLength {keywords::Auto {}};
        return computed::BackgroundSize::LengthSize {ComputedBackgroundSizeLength(lengths.Width, state),
                                                     krys::move(height)};
      });
  }

  void Serialiser<computed::BackgroundSize>::operator()(StringBuilder &builder,
                                                        const computed::BackgroundSize &value,
                                                        const RenderStyle &style) noexcept
  {
    krys::SwitchOn(
      value, [&](const keywords::Cover &keyword) { Serialise(builder, keyword, style); },
      [&](const keywords::Contain &keyword) { Serialise(builder, keyword, style); },
      [&](const computed::BackgroundSize::LengthSize &lengthSize)
      {
        // FIXME: This should probably serialize just the first value if the second is `auto` but this
        // currently causes a WPT test to fail.
        if (lengthSize.Width().IsAuto() && lengthSize.Height().IsAuto())
        {
          Serialise(builder, keywords::Auto {}, style);
        }
        else
        {
          Serialise(builder, lengthSize, style);
        }
      });
  }
}
