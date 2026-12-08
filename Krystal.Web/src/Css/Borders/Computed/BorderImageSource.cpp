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

#include "Krystal.Web/Css/Borders/Computed/BorderImageSource.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  computed::BorderImageSource
    ToComputed<computed::BorderImageSource>::operator()(const specified::ImageOrNone &value,
                                                        const style::BuilderState &state) noexcept
  {
    const auto *specified = std::get_if<specified::Image>(&value.Value);
    if (!specified)
    {
      return keywords::None {};
    }

    auto image = state.CreateStyleImage(*specified);
    if (!image)
    {
      return keywords::None {};
    }

    return computed::ImageWrapper {Ref<StyleImage> {krys::move(image)}};
  }

  bool Blending<computed::BorderImageSource>::CanBlend(const computed::BorderImageSource &a,
                                                       const computed::BorderImageSource &b) noexcept
  {
    return !a.IsNone() && !b.IsNone();
  }

  computed::BorderImageSource
    Blending<computed::BorderImageSource>::Blend(const computed::BorderImageSource &a,
                                                 const computed::BorderImageSource &b,
                                                 const style::interpolation::Context &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));
    return css::Blend(*a.TryImage(), *b.TryImage(), context);
  }
}
