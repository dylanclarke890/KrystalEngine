/*
 * Copyright (C) 2016-2019 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/SVG/Properties/ValuePropertyList.hpp"
#include "Krystal.Web/SVG/SVGLength.hpp"

namespace krys::web
{
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGLengthList
  class SVGLengthList final : public svg::ValuePropertyList<SVGLength>
  {
    using Base = svg::ValuePropertyList<SVGLength>;
    using Base::Base;

  private:
    svg::LengthDirection _lengthMode {svg::LengthDirection::Unspecified};

  public:
    KRYS_NODISCARD static Ref<SVGLengthList>
      Create(svg::LengthDirection lengthMode = svg::LengthDirection::Unspecified) noexcept
    {
      return AdoptRef(*new SVGLengthList(lengthMode));
    }

    KRYS_NODISCARD static Ref<SVGLengthList> Create(svg::PropertyOwner *owner, svg::PropertyAccess access,
                                                    svg::LengthDirection lengthMode) noexcept
    {
      return AdoptRef(*new SVGLengthList(owner, access, lengthMode));
    }

    KRYS_NODISCARD static Ref<SVGLengthList> Create(const SVGLengthList &other,
                                                    svg::PropertyAccess access) noexcept
    {
      return AdoptRef(*new SVGLengthList(other, access));
    }

    KRYS_NODISCARD svg::LengthDirection Direction() const noexcept
    {
      return _lengthMode;
    }

    bool Parse(DOMStringView) noexcept;

    KRYS_NODISCARD DOMString ValueAsString() const noexcept override;

  private:
    SVGLengthList(svg::LengthDirection lengthMode) noexcept : _lengthMode(lengthMode)
    {
    }

    SVGLengthList(svg::PropertyOwner *owner, svg::PropertyAccess access,
                  svg::LengthDirection lengthMode) noexcept
        : Base(owner, access), _lengthMode(lengthMode)
    {
    }

    SVGLengthList(const SVGLengthList &other, svg::PropertyAccess access) noexcept
        : Base(other, access), _lengthMode(other.Direction())
    {
    }
  };
}
