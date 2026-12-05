/*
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"

namespace krys
{
  class Colour;
}

namespace krys::web::css
{
  /// @brief A `<color>` value.
  class ColorValue final : public css::Value
  {
    friend class ValuePool;
    friend class StaticValuePool;
    friend LazyNeverDestroyed<ColorValue>;

  private:
    css::specified::Color _color;

    explicit ColorValue(css::specified::Color color) noexcept;

    explicit ColorValue(Colour color) noexcept;

    ColorValue(StaticValueTag, Colour color) noexcept;

  public:
    KRYS_NODISCARD static Ref<ColorValue> Create(css::specified::Color color) noexcept;

    KRYS_NODISCARD static Ref<ColorValue> Create(Colour color) noexcept;

    KRYS_NODISCARD const css::specified::Color &GetColor() const noexcept
    {
      return _color;
    }

    KRYS_NODISCARD CSSOMString CustomCSSText(const SerialisationContext &context) const noexcept;

    KRYS_NODISCARD bool Equals(const ColorValue &other) const noexcept;

    KRYS_NODISCARD IterationStatus
      CustomVisitChildren(KRYS_NOESCAPE const Func<IterationStatus(css::Value &)> &func) const noexcept;

    /// @brief The absolute colour of a `ColorValue` or an absolute colour keyword; otherwise an invalid
    /// colour.
    KRYS_NODISCARD static Colour GetAbsoluteColor(const Value &value) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::ColorValue)
  KRYS_NODISCARD static bool IsType(const krys::web::css::Value &value) noexcept
  {
    return value.Type() == krys::web::css::ValueType::Color;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
