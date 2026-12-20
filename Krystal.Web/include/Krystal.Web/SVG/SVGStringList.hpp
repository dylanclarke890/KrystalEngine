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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/SVG/Properties/PrimitiveList.hpp"

namespace krys::web
{
  /// @brief A list of strings reflecting an attribute that's a set of space-separated or comma-separated
  /// tokens.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGStringList
  class SVGStringList final : public svg::PrimitiveList<DOMString>
  {
    using Base = svg::PrimitiveList<DOMString>;
    using Base::_items;

  public:
    enum class Separator : uint8
    {
      Space,
      Comma,
    };

  private:
    Separator _separator;

  public:
    KRYS_NODISCARD static Ref<SVGStringList> Create(svg::PropertyOwner *owner,
                                                    Separator separator = Separator::Space) noexcept
    {
      return AdoptRef(*new SVGStringList(owner, separator));
    }

    /// @brief Sets the list to the tokens of @p string; it holds an empty string if @p string has none, so
    /// that an attribute that's present but empty differs from one that's absent.
    /// @see https://html.spec.whatwg.org/multipage/common-microsyntaxes.html#set-of-space-separated-tokens
    /// @see https://html.spec.whatwg.org/multipage/common-microsyntaxes.html#set-of-comma-separated-tokens
    void Reset(DOMStringView string) noexcept;

    KRYS_NODISCARD DOMString ValueAsString() const noexcept override;

  private:
    SVGStringList(svg::PropertyOwner *owner, Separator separator) noexcept
        : Base(owner), _separator(separator)
    {
    }
  };
}
