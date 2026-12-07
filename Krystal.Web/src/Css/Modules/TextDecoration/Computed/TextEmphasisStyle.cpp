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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextEmphasisStyle.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextEmphasisStyle.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::style
{
  KRYS_NODISCARD static TextEmphasisMark DefaultTextEmphasisMark(WritingMode mode) noexcept
  {
    // "If only filled or open is specified, the shape keyword computes to circle in horizontal typographic
    // modes and sesame in vertical typographic modes." -
    // https://drafts.csswg.org/css-text-decor/#propdef-text-emphasis-style

    return mode.IsVerticalTypographic() ? TextEmphasisMark::Sesame : TextEmphasisMark::Circle;
  }

  KRYS_NODISCARD static css::computed::TextEmphasisStyle::Shape
    DefaultTextEmphasisShape(WritingMode writingMode, TextEmphasisFill fill) noexcept
  {
    return {.Fill = fill, .Mark = DefaultTextEmphasisMark(writingMode)};
  }

  namespace
  {
    // The emphasis marks, filled and open.
    constexpr utf8_stringview Bullet = u8"•";
    constexpr utf8_stringview WhiteBullet = u8"◦";
    constexpr utf8_stringview BlackCircle = u8"●";
    constexpr utf8_stringview WhiteCircle = u8"○";
    constexpr utf8_stringview Fisheye = u8"◉";
    constexpr utf8_stringview Bullseye = u8"◎";
    constexpr utf8_stringview BlackUpPointingTriangle = u8"▲";
    constexpr utf8_stringview WhiteUpPointingTriangle = u8"△";
    constexpr utf8_stringview SesameDot = u8"﹅";
    constexpr utf8_stringview WhiteSesameDot = u8"﹆";

    KRYS_NODISCARD const CSSOMStringAtom &
      MarkStringFromShape(const css::computed::TextEmphasisStyle::Shape &markShape) noexcept
    {
      auto pick = [&](const CSSOMStringAtom &filled, const CSSOMStringAtom &open) -> const CSSOMStringAtom &
      {
        return markShape.Fill == TextEmphasisFill::Filled ? filled : open;
      };

      switch (markShape.Mark)
      {
        case TextEmphasisMark::Dot:
        {
          static const CSSOMStringAtom filledDotString {Bullet};
          static const CSSOMStringAtom openDotString {WhiteBullet};
          return pick(filledDotString, openDotString);
        }
        case TextEmphasisMark::Circle:
        {
          static const CSSOMStringAtom filledCircleString {BlackCircle};
          static const CSSOMStringAtom openCircleString {WhiteCircle};
          return pick(filledCircleString, openCircleString);
        }
        case TextEmphasisMark::DoubleCircle:
        {
          static const CSSOMStringAtom filledDoubleCircleString {Fisheye};
          static const CSSOMStringAtom openDoubleCircleString {Bullseye};
          return pick(filledDoubleCircleString, openDoubleCircleString);
        }
        case TextEmphasisMark::Triangle:
        {
          static const CSSOMStringAtom filledTriangleString {BlackUpPointingTriangle};
          static const CSSOMStringAtom openTriangleString {WhiteUpPointingTriangle};
          return pick(filledTriangleString, openTriangleString);
        }
        case TextEmphasisMark::Sesame:
        {
          static const CSSOMStringAtom filledSesameString {SesameDot};
          static const CSSOMStringAtom openSesameString {WhiteSesameDot};
          return pick(filledSesameString, openSesameString);
        }
      }

      krys_debug_assert_msg(false, "Unreachable");
      return CSSOMStringAtom::Empty();
    }
  }

  // MARK: - Conversion
  css::computed::TextEmphasisStyle
    CSSValueConversion<css::computed::TextEmphasisStyle>::operator()(BuilderState &state,
                                                                     const css::Value &value) noexcept
  {
    using Computed = css::computed::TextEmphasisStyle;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::TextEmphasisStyle>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }

    auto computedFill = [](const css::specified::TextEmphasisFill &fill)
    {
      return FromValueId<TextEmphasisFill>(css::detail::TypedKeyword(fill));
    };
    auto computedMark = [](const css::specified::TextEmphasisMark &mark)
    {
      return FromValueId<TextEmphasisMark>(css::detail::TypedKeyword(mark));
    };
    return krys::SwitchOn(
      typed->Get(), [](css::keywords::None) -> Computed { return css::keywords::None {}; },
      [&](const css::specified::TextEmphasisFill &fill) -> Computed
      { return DefaultTextEmphasisShape(state.Style().GetWritingMode(), computedFill(fill)); },
      [&](const css::specified::TextEmphasisMark &mark) -> Computed
      { return Computed::Shape {.Mark = computedMark(mark)}; },
      [&](const css::SpaceSeparatedTuple<css::specified::TextEmphasisFill, css::specified::TextEmphasisMark>
            &shape) -> Computed
      { return Computed::Shape {.Fill = computedFill(get<0>(shape)), .Mark = computedMark(get<1>(shape))}; },
      [](const CSSOMStringAtom &string) -> Computed { return CSSOMStringAtom {string}; });
  }
}

namespace krys::web::css::computed
{
  CSSOMStringAtom TextEmphasisStyle::MarkString() const noexcept
  {
    return krys::SwitchOn(
      Value, [&](const css::keywords::None &) -> CSSOMStringAtom { return null; },
      [&](const Shape &shape) -> CSSOMStringAtom { return style::MarkStringFromShape(shape); },
      [&](const CSSOMStringAtom &customMark) -> CSSOMStringAtom { return customMark; });
  }
}
