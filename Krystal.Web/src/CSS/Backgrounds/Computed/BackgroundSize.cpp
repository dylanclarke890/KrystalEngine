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

#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundSize.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD computed::BackgroundSizeLength
      ComputedBackgroundSizeLength(const specified::BackgroundSizeLength &length,
                                   const ComputationContext &context) noexcept
    {
      return krys::SwitchOn(
        length, [](keywords::Auto) -> computed::BackgroundSizeLength { return keywords::Auto {}; },
        [&](
          const specified::LengthPercentage<NonNegative> &lengthPercentage) -> computed::BackgroundSizeLength
        { return {ToComputed(lengthPercentage, context)}; });
    }
  }
}

namespace krys::web::css::traits
{
  computed::BackgroundSize
    ToComputed<computed::BackgroundSize>::operator()(const specified::BackgroundSize &value,
                                                     const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::Cover) -> computed::BackgroundSize { return keywords::Cover {}; },
      [](keywords::Contain) -> computed::BackgroundSize { return keywords::Contain {}; },
      [&](const specified::BackgroundSizeLengths &lengths) -> computed::BackgroundSize
      {
        return computed::BackgroundSize::LengthSize {ComputedBackgroundSizeLength(lengths.Width(), context),
                                                     ComputedBackgroundSizeLength(lengths.Height(), context)};
      });
  }

  void Serialise<computed::BackgroundSize>::operator()(StringBuilder &builder,
                                                       const computed::BackgroundSize &value) noexcept
  {
    krys::SwitchOn(
      value, [&](const keywords::Cover &keyword) { css::Serialise(builder, keyword); },
      [&](const keywords::Contain &keyword) { css::Serialise(builder, keyword); },
      // Both values, even when the height is `auto`.
      [&](const computed::BackgroundSize::LengthSize &lengthSize) { css::Serialise(builder, lengthSize); });
  }

  bool Blend<computed::BackgroundSize>::CanBlend(const computed::BackgroundSize &a,
                                                 const computed::BackgroundSize &b) noexcept
  {
    if (!a.HasSameType(b))
    {
      return false;
    }

    if (!a.IsLengthSize())
    {
      return true;
    }

    return css::CanBlend(*a.TryLengthSize(), *b.TryLengthSize());
  }

  computed::BackgroundSize
    Blend<computed::BackgroundSize>::operator()(const computed::BackgroundSize &a,
                                                const computed::BackgroundSize &b,
                                                const BlendingContext &context) noexcept
  {
    krys_debug_assert(a.HasSameType(b));

    if (!a.IsLengthSize())
    {
      return context.Progress ? b : a;
    }

    return css::Blend(*a.TryLengthSize(), *b.TryLengthSize(), context);
  }
}
