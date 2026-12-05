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

#pragma once

#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelectionAlgorithm.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  // <'font-style'> = normal | italic | oblique <angle [-90deg,90deg]>?
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-style
  struct FontStyle
  {
    using Angle = css::computed::Angle<css::Range {-90, 90}>;

    FontStyle(css::keywords::Normal) noexcept : _platformSlope {std::nullopt}
    {
    }

    FontStyle(css::keywords::Italic) noexcept
        : _platformSlope {ItalicValue()}, _platformAxis {FontStyleAxis::ital}
    {
    }

    FontStyle(css::keywords::Oblique) noexcept : _platformSlope {ItalicValue()}
    {
    }

    FontStyle(Angle angle) noexcept
        : _platformSlope {FontSelectionValue::ClampFloat(static_cast<float>(angle.Value))}

    {
    }

    FontStyle(Maybe<FontSelectionValue> slope, FontStyleAxis axis) noexcept
        : _platformSlope {slope}, _platformAxis {axis}
    {
    }

    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return !_platformSlope && _platformAxis == FontStyleAxis::slnt;
    }

    KRYS_NODISCARD bool IsItalic() const noexcept
    {
      return _platformSlope == ItalicValue() && _platformAxis == FontStyleAxis::ital;
    }

    KRYS_NODISCARD bool IsOblique() const noexcept
    {
      return _platformSlope.has_value() && _platformAxis == FontStyleAxis::slnt;
    }

    KRYS_NODISCARD Maybe<Angle> GetAngle() const noexcept
    {
      return _platformSlope ? Maybe<Angle> {Angle {static_cast<float>(*_platformSlope)}} : std::nullopt;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (!_platformSlope || !*_platformSlope)
      {
        return visitor(css::keywords::Normal {});
      }
      if (*_platformSlope == ItalicValue())
      {
        if (_platformAxis == FontStyleAxis::ital)
        {
          return visitor(css::keywords::Italic {});
        }
        return visitor(css::keywords::Oblique {});
      }
      return visitor(
        css::SpaceSeparatedTuple {css::keywords::Oblique {}, Angle {static_cast<float>(*_platformSlope)}});
    }

    KRYS_NODISCARD Maybe<FontSelectionValue> PlatformSlope() const noexcept
    {
      return _platformSlope;
    }

    KRYS_NODISCARD FontStyleAxis PlatformAxis() const noexcept
    {
      return _platformAxis;
    }

    // NOTE: This is not if the value would compute to the keyword `italic`, but rather a more general whether
    // the slope is large enough to be considered "italic" (see `web::ItalicThreshold()`).
    KRYS_NODISCARD bool IsConsideredItalic() const noexcept
    {
      return web::IsItalic(_platformSlope);
    }

    KRYS_NODISCARD bool operator==(const FontStyle &) const noexcept = default;

  private:
    Maybe<FontSelectionValue> _platformSlope;
    FontStyleAxis _platformAxis {FontStyleAxis::slnt};
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::FontStyle>
  {
    KRYS_NODISCARD css::computed::FontStyle operator()(BuilderState &, const css::Value &) noexcept;
  };

  // `FontStyle` is special-cased to return a `css::FontStyleWithAngleValue`.
  template <>
  struct CSSValueCreation<css::computed::FontStyle>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::FontStyle &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::FontStyle>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::FontStyle &,
                                        const css::computed::FontStyle &) noexcept;

    KRYS_NODISCARD static css::computed::FontStyle Blend(const css::computed::FontStyle &,
                                                         const css::computed::FontStyle &,
                                                         const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::FontStyle)
