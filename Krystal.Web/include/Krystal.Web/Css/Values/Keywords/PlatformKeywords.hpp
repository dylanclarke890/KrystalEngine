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
#include "Krystal.Paint/CompositeOperator.hpp"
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
      {BlendMode::Normal, web::css::ValueId::Normal},
      {BlendMode::Multiply, web::css::ValueId::Multiply},
      {BlendMode::Screen, web::css::ValueId::Screen},
      {BlendMode::Darken, web::css::ValueId::Darken},
      {BlendMode::Lighten, web::css::ValueId::Lighten},
      {BlendMode::Overlay, web::css::ValueId::Overlay},
      {BlendMode::ColorDodge, web::css::ValueId::ColorDodge},
      {BlendMode::ColorBurn, web::css::ValueId::ColorBurn},
      {BlendMode::HardLight, web::css::ValueId::HardLight},
      {BlendMode::SoftLight, web::css::ValueId::SoftLight},
      {BlendMode::Difference, web::css::ValueId::Difference},
      {BlendMode::Exclusion, web::css::ValueId::Exclusion},
      {BlendMode::Hue, web::css::ValueId::Hue},
      {BlendMode::Saturation, web::css::ValueId::Saturation},
      {BlendMode::Color, web::css::ValueId::Color},
      {BlendMode::Luminosity, web::css::ValueId::Luminosity},
      {BlendMode::PlusDarker, web::css::ValueId::PlusDarker},
      {BlendMode::PlusLighter, web::css::ValueId::PlusLighter},
    });
  }

  consteval auto EnumKeywords(CompositeOperation) noexcept
  {
    return web::css::KeywordTable<CompositeOperation>({
      {CompositeOperation::Replace, web::css::ValueId::Replace},
      {CompositeOperation::Add, web::css::ValueId::Add},
      {CompositeOperation::Accumulate, web::css::ValueId::Accumulate},
    });
  }

  consteval auto EnumKeywords(CompositeOperator) noexcept
  {
    return web::css::KeywordTable<CompositeOperator>({
      {CompositeOperator::SourceOver, web::css::ValueId::Add},
      {CompositeOperator::SourceIn, web::css::ValueId::Intersect},
      {CompositeOperator::SourceOut, web::css::ValueId::Subtract},
      {CompositeOperator::Xor, web::css::ValueId::Exclude},
    });
  }

  consteval auto EnumKeywords(LineCap) noexcept
  {
    return web::css::KeywordTable<LineCap>({
      {LineCap::Butt, web::css::ValueId::Butt},
      {LineCap::Round, web::css::ValueId::Round},
      {LineCap::Square, web::css::ValueId::Square},
    });
  }

  consteval auto EnumKeywords(LineJoin) noexcept
  {
    return web::css::KeywordTable<LineJoin>({
      {LineJoin::Miter, web::css::ValueId::Miter},
      {LineJoin::Round, web::css::ValueId::Round},
      {LineJoin::Bevel, web::css::ValueId::Bevel},
    });
  }

  consteval auto EnumKeywords(WindRule) noexcept
  {
    return web::css::KeywordTable<WindRule>({
      {WindRule::NonZero, web::css::ValueId::Nonzero},
      {WindRule::EvenOdd, web::css::ValueId::Evenodd},
    });
  }
}

namespace krys::text
{
  consteval auto EnumKeywords(TextDirection) noexcept
  {
    return web::css::KeywordTable<TextDirection>({
      {TextDirection::LTR, web::css::ValueId::Ltr},
      {TextDirection::RTL, web::css::ValueId::Rtl},
    });
  }
}

namespace krys::web
{
  consteval auto EnumKeywords(FontOpticalSizing) noexcept
  {
    return css::KeywordTable<FontOpticalSizing>({
      {FontOpticalSizing::None, css::ValueId::None},
      {FontOpticalSizing::Auto, css::ValueId::Auto},
    });
  }

  consteval auto EnumKeywords(FontSizeAdjust::Metric) noexcept
  {
    return css::KeywordTable<FontSizeAdjust::Metric>({
      {FontSizeAdjust::Metric::ExHeight, css::ValueId::ExHeight},
      {FontSizeAdjust::Metric::CapHeight, css::ValueId::CapHeight},
      {FontSizeAdjust::Metric::ChWidth, css::ValueId::ChWidth},
      {FontSizeAdjust::Metric::IcWidth, css::ValueId::IcWidth},
      {FontSizeAdjust::Metric::IcHeight, css::ValueId::IcHeight},
    });
  }

  consteval auto EnumKeywords(FontSynthesisLonghandValue) noexcept
  {
    return css::KeywordTable<FontSynthesisLonghandValue>({
      {FontSynthesisLonghandValue::None, css::ValueId::None},
      {FontSynthesisLonghandValue::Auto, css::ValueId::Auto},
    });
  }

  consteval auto EnumKeywords(FontVariantCaps) noexcept
  {
    return css::KeywordTable<FontVariantCaps>({
      {FontVariantCaps::Normal, css::ValueId::Normal},
      {FontVariantCaps::Small, css::ValueId::SmallCaps},
      {FontVariantCaps::AllSmall, css::ValueId::AllSmallCaps},
      {FontVariantCaps::Petite, css::ValueId::PetiteCaps},
      {FontVariantCaps::AllPetite, css::ValueId::AllPetiteCaps},
      {FontVariantCaps::Unicase, css::ValueId::Unicase},
      {FontVariantCaps::Titling, css::ValueId::TitlingCaps},
    });
  }

  consteval auto EnumKeywords(FontVariantEmoji) noexcept
  {
    return css::KeywordTable<FontVariantEmoji>({
      {FontVariantEmoji::Normal, css::ValueId::Normal},
      {FontVariantEmoji::Text, css::ValueId::Text},
      {FontVariantEmoji::Emoji, css::ValueId::Emoji},
      {FontVariantEmoji::Unicode, css::ValueId::Unicode},
    });
  }

  consteval auto EnumKeywords(FontVariantPosition) noexcept
  {
    return css::KeywordTable<FontVariantPosition>({
      {FontVariantPosition::Normal, css::ValueId::Normal},
      {FontVariantPosition::Subscript, css::ValueId::Sub},
      {FontVariantPosition::Superscript, css::ValueId::Super},
    });
  }

  consteval auto EnumKeywords(Kerning) noexcept
  {
    return css::KeywordTable<Kerning>({
      {Kerning::Auto, css::ValueId::Auto},
      {Kerning::Normal, css::ValueId::Normal},
      {Kerning::NoShift, css::ValueId::None},
    });
  }

  consteval auto EnumKeywords(OverflowAnchor) noexcept
  {
    return css::KeywordTable<OverflowAnchor>({
      {OverflowAnchor::Auto, css::ValueId::Auto},
      {OverflowAnchor::None, css::ValueId::None},
    });
  }

  consteval auto EnumKeywords(OverscrollBehavior) noexcept
  {
    return css::KeywordTable<OverscrollBehavior>({
      {OverscrollBehavior::Auto, css::ValueId::Auto},
      {OverscrollBehavior::Contain, css::ValueId::Contain},
      {OverscrollBehavior::None, css::ValueId::None},
    });
  }

  consteval auto EnumKeywords(StyleWritingMode) noexcept
  {
    return css::KeywordTable<StyleWritingMode>({
      {StyleWritingMode::HorizontalTb, css::ValueId::HorizontalTb},
      {StyleWritingMode::SidewaysLr, css::ValueId::SidewaysLr},
      {StyleWritingMode::HorizontalBt, css::ValueId::HorizontalBt},
      {StyleWritingMode::SidewaysRl, css::ValueId::SidewaysRl},
      {StyleWritingMode::VerticalLr, css::ValueId::VerticalLr},
      {StyleWritingMode::VerticalRl, css::ValueId::VerticalRl},
      // Also accepted, but not how it's written out.
      {StyleWritingMode::HorizontalTb, css::ValueId::Lr},
      {StyleWritingMode::HorizontalTb, css::ValueId::LrTb},
      {StyleWritingMode::HorizontalTb, css::ValueId::Rl},
      {StyleWritingMode::HorizontalTb, css::ValueId::RlTb},
      {StyleWritingMode::VerticalRl, css::ValueId::Tb},
      {StyleWritingMode::VerticalRl, css::ValueId::TbRl},
    });
  }

  consteval auto EnumKeywords(TextOrientation) noexcept
  {
    return css::KeywordTable<TextOrientation>({
      {TextOrientation::Mixed, css::ValueId::Mixed},
      {TextOrientation::Upright, css::ValueId::Upright},
      {TextOrientation::Sideways, css::ValueId::Sideways},
    });
  }

  consteval auto EnumKeywords(TextRenderingMode) noexcept
  {
    return css::KeywordTable<TextRenderingMode>({
      {TextRenderingMode::Auto, css::ValueId::Auto},
      {TextRenderingMode::OptimizeSpeed, css::ValueId::OptimizeSpeed},
      {TextRenderingMode::OptimizeLegibility, css::ValueId::OptimizeLegibility},
      {TextRenderingMode::GeometricPrecision, css::ValueId::GeometricPrecision},
    });
  }

  consteval auto EnumKeywords(TextSpacingTrim::TrimType) noexcept
  {
    return css::KeywordTable<TextSpacingTrim::TrimType>({
      {TextSpacingTrim::TrimType::SpaceAll, css::ValueId::SpaceAll},
      {TextSpacingTrim::TrimType::TrimAll, css::ValueId::TrimAll},
      {TextSpacingTrim::TrimType::Auto, css::ValueId::Auto},
    });
  }
}
