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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Images/Computed/ImageOrNone.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::ImageOrNone SpecifiedConversion<css::computed::ImageOrNone>::operator()(
    BuilderState &state, const css::specified::ImageOrNone &value) noexcept
  {
    const auto *specified = std::get_if<css::specified::Image>(&value.Value);
    if (!specified)
    {
      return css::keywords::None {};
    }

    auto image = state.CreateStyleImage(*specified);
    if (!image)
    {
      return css::keywords::None {};
    }

    return css::computed::ImageWrapper {Ref<StyleImage> {krys::move(image)}};
  }

  // MARK: - Blending
  bool Blending<css::computed::ImageOrNone>::CanBlend(const css::computed::ImageOrNone &a,
                                                      const css::computed::ImageOrNone &b) noexcept
  {
    return !a.IsNone() && !b.IsNone();
  }

  css::computed::ImageOrNone
    Blending<css::computed::ImageOrNone>::Blend(const css::computed::ImageOrNone &a,
                                                const css::computed::ImageOrNone &b,
                                                const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));
    return Blending<css::computed::ImageWrapper> {}.Blend(*a.TryImage(), *b.TryImage(), context);
  }
}
