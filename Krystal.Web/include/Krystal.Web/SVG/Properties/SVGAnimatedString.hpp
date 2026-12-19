/*
 * Copyright (C) 2024 Igalia S.L. All rights reserved.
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

#pragma once

#include "Krystal.Web/SVG/Properties/AnimatedPrimitiveProperty.hpp"

namespace krys::web::svg
{
  // Instantiated once in SVGAnimatedPropertyImpl.cpp (see SVGAnimatedPropertyImpl.hpp).
  extern template class svg::SharedPrimitiveProperty<DOMString>;
  extern template class svg::AnimatedPrimitiveProperty<DOMString>;
}

namespace krys::web
{
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGAnimatedString
  class SVGAnimatedString : public svg::AnimatedPrimitiveProperty<DOMString>
  {
  public:
    KRYS_NODISCARD static Ref<SVGAnimatedString> Create(SVGElement *contextElement) noexcept
    {
      return AdoptRef(*new SVGAnimatedString(contextElement));
    }

  protected:
    SVGAnimatedString(SVGElement *contextElement) noexcept
        : svg::AnimatedPrimitiveProperty<DOMString>(contextElement)
    {
    }
  };
}
