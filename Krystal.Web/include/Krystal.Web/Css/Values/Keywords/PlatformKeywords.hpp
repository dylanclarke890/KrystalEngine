/*
 * Copyright (C) 2007 Alexey Proskuryakov <ap@nypop.com>.
 * Copyright (C) 2008-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (C) 2009 Jeff Schiller <codedread@gmail.com>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Maths/CompositeOperation.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Text/TextDirection.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSizeAdjust.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

/// @file
/// @brief The keywords of enums from code that doesn't know about CSS. The other enums have theirs next to
/// them.

namespace krys
{
  consteval auto EnumKeywords(BlendMode) noexcept
  {
    return web::css::KeywordTable<BlendMode>({
      {BlendMode::Normal, web::css::KeywordId::Normal},
      {BlendMode::Multiply, web::css::KeywordId::Multiply},
      {BlendMode::Screen, web::css::KeywordId::Screen},
      {BlendMode::Darken, web::css::KeywordId::Darken},
      {BlendMode::Lighten, web::css::KeywordId::Lighten},
      {BlendMode::Overlay, web::css::KeywordId::Overlay},
      {BlendMode::ColorDodge, web::css::KeywordId::ColorDodge},
      {BlendMode::ColorBurn, web::css::KeywordId::ColorBurn},
      {BlendMode::HardLight, web::css::KeywordId::HardLight},
      {BlendMode::SoftLight, web::css::KeywordId::SoftLight},
      {BlendMode::Difference, web::css::KeywordId::Difference},
      {BlendMode::Exclusion, web::css::KeywordId::Exclusion},
      {BlendMode::Hue, web::css::KeywordId::Hue},
      {BlendMode::Saturation, web::css::KeywordId::Saturation},
      {BlendMode::Color, web::css::KeywordId::Color},
      {BlendMode::Luminosity, web::css::KeywordId::Luminosity},
      {BlendMode::PlusDarker, web::css::KeywordId::PlusDarker},
      {BlendMode::PlusLighter, web::css::KeywordId::PlusLighter},
    });
  }

  consteval auto EnumKeywords(CompositeOperation) noexcept
  {
    return web::css::KeywordTable<CompositeOperation>({
      {CompositeOperation::Replace, web::css::KeywordId::Replace},
      {CompositeOperation::Add, web::css::KeywordId::Add},
      {CompositeOperation::Accumulate, web::css::KeywordId::Accumulate},
    });
  }

  consteval auto EnumKeywords(LineCap) noexcept
  {
    return web::css::KeywordTable<LineCap>({
      {LineCap::Butt, web::css::KeywordId::Butt},
      {LineCap::Round, web::css::KeywordId::Round},
      {LineCap::Square, web::css::KeywordId::Square},
    });
  }

  consteval auto EnumKeywords(LineJoin) noexcept
  {
    return web::css::KeywordTable<LineJoin>({
      {LineJoin::Miter, web::css::KeywordId::Miter},
      {LineJoin::Round, web::css::KeywordId::Round},
      {LineJoin::Bevel, web::css::KeywordId::Bevel},
    });
  }

  consteval auto EnumKeywords(WindRule) noexcept
  {
    return web::css::KeywordTable<WindRule>({
      {WindRule::NonZero, web::css::KeywordId::Nonzero},
      {WindRule::EvenOdd, web::css::KeywordId::Evenodd},
    });
  }
}

namespace krys::text
{
  consteval auto EnumKeywords(TextDirection) noexcept
  {
    return web::css::KeywordTable<TextDirection>({
      {TextDirection::LTR, web::css::KeywordId::Ltr},
      {TextDirection::RTL, web::css::KeywordId::Rtl},
    });
  }
}

namespace krys::web
{
  consteval auto EnumKeywords(FontOpticalSizing) noexcept
  {
    return css::KeywordTable<FontOpticalSizing>({
      {FontOpticalSizing::None, css::KeywordId::None},
      {FontOpticalSizing::Auto, css::KeywordId::Auto},
    });
  }

  consteval auto EnumKeywords(FontSizeAdjust::Metric) noexcept
  {
    return css::KeywordTable<FontSizeAdjust::Metric>({
      {FontSizeAdjust::Metric::ExHeight, css::KeywordId::ExHeight},
      {FontSizeAdjust::Metric::CapHeight, css::KeywordId::CapHeight},
      {FontSizeAdjust::Metric::ChWidth, css::KeywordId::ChWidth},
      {FontSizeAdjust::Metric::IcWidth, css::KeywordId::IcWidth},
      {FontSizeAdjust::Metric::IcHeight, css::KeywordId::IcHeight},
    });
  }

  consteval auto EnumKeywords(FontSynthesisLonghandValue) noexcept
  {
    return css::KeywordTable<FontSynthesisLonghandValue>({
      {FontSynthesisLonghandValue::None, css::KeywordId::None},
      {FontSynthesisLonghandValue::Auto, css::KeywordId::Auto},
    });
  }

  consteval auto EnumKeywords(FontVariantCaps) noexcept
  {
    return css::KeywordTable<FontVariantCaps>({
      {FontVariantCaps::Normal, css::KeywordId::Normal},
      {FontVariantCaps::Small, css::KeywordId::SmallCaps},
      {FontVariantCaps::AllSmall, css::KeywordId::AllSmallCaps},
      {FontVariantCaps::Petite, css::KeywordId::PetiteCaps},
      {FontVariantCaps::AllPetite, css::KeywordId::AllPetiteCaps},
      {FontVariantCaps::Unicase, css::KeywordId::Unicase},
      {FontVariantCaps::Titling, css::KeywordId::TitlingCaps},
    });
  }

  consteval auto EnumKeywords(FontVariantEmoji) noexcept
  {
    return css::KeywordTable<FontVariantEmoji>({
      {FontVariantEmoji::Normal, css::KeywordId::Normal},
      {FontVariantEmoji::Text, css::KeywordId::Text},
      {FontVariantEmoji::Emoji, css::KeywordId::Emoji},
      {FontVariantEmoji::Unicode, css::KeywordId::Unicode},
    });
  }

  consteval auto EnumKeywords(FontVariantPosition) noexcept
  {
    return css::KeywordTable<FontVariantPosition>({
      {FontVariantPosition::Normal, css::KeywordId::Normal},
      {FontVariantPosition::Subscript, css::KeywordId::Sub},
      {FontVariantPosition::Superscript, css::KeywordId::Super},
    });
  }

  consteval auto EnumKeywords(Kerning) noexcept
  {
    return css::KeywordTable<Kerning>({
      {Kerning::Auto, css::KeywordId::Auto},
      {Kerning::Normal, css::KeywordId::Normal},
      {Kerning::NoShift, css::KeywordId::None},
    });
  }

  consteval auto EnumKeywords(OverflowAnchor) noexcept
  {
    return css::KeywordTable<OverflowAnchor>({
      {OverflowAnchor::Auto, css::KeywordId::Auto},
      {OverflowAnchor::None, css::KeywordId::None},
    });
  }

  consteval auto EnumKeywords(OverscrollBehavior) noexcept
  {
    return css::KeywordTable<OverscrollBehavior>({
      {OverscrollBehavior::Auto, css::KeywordId::Auto},
      {OverscrollBehavior::Contain, css::KeywordId::Contain},
      {OverscrollBehavior::None, css::KeywordId::None},
    });
  }

  consteval auto EnumKeywords(StyleWritingMode) noexcept
  {
    return css::KeywordTable<StyleWritingMode>({
      {StyleWritingMode::HorizontalTb, css::KeywordId::HorizontalTb},
      {StyleWritingMode::SidewaysLr, css::KeywordId::SidewaysLr},
      {StyleWritingMode::SidewaysRl, css::KeywordId::SidewaysRl},
      {StyleWritingMode::VerticalLr, css::KeywordId::VerticalLr},
      {StyleWritingMode::VerticalRl, css::KeywordId::VerticalRl},
      // Also accepted, but not how it's written out.
      {StyleWritingMode::HorizontalTb, css::KeywordId::Lr},
      {StyleWritingMode::HorizontalTb, css::KeywordId::LrTb},
      {StyleWritingMode::HorizontalTb, css::KeywordId::Rl},
      {StyleWritingMode::HorizontalTb, css::KeywordId::RlTb},
      {StyleWritingMode::VerticalRl, css::KeywordId::Tb},
      {StyleWritingMode::VerticalRl, css::KeywordId::TbRl},
    });
  }

  consteval auto EnumKeywords(TextOrientation) noexcept
  {
    return css::KeywordTable<TextOrientation>({
      {TextOrientation::Mixed, css::KeywordId::Mixed},
      {TextOrientation::Upright, css::KeywordId::Upright},
      {TextOrientation::Sideways, css::KeywordId::Sideways},
    });
  }

  consteval auto EnumKeywords(TextRenderingMode) noexcept
  {
    return css::KeywordTable<TextRenderingMode>({
      {TextRenderingMode::Auto, css::KeywordId::Auto},
      {TextRenderingMode::OptimizeSpeed, css::KeywordId::OptimizeSpeed},
      {TextRenderingMode::OptimizeLegibility, css::KeywordId::OptimizeLegibility},
      {TextRenderingMode::GeometricPrecision, css::KeywordId::GeometricPrecision},
    });
  }

  consteval auto EnumKeywords(TextSpacingTrim::TrimType) noexcept
  {
    return css::KeywordTable<TextSpacingTrim::TrimType>({
      {TextSpacingTrim::TrimType::SpaceAll, css::KeywordId::SpaceAll},
      {TextSpacingTrim::TrimType::TrimAll, css::KeywordId::TrimAll},
      {TextSpacingTrim::TrimType::Auto, css::KeywordId::Auto},
    });
  }
}
