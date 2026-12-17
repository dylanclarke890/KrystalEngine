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
#include "Krystal.Text/TextDirection.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSizeAdjust.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

/// @file
/// @brief The keywords of enums from code that doesn't know about CSS. The other enums have theirs next to
/// them.

namespace krys
{
  consteval auto EnumKeywords(CompositeOperation) noexcept
  {
    return web::css::KeywordTable<CompositeOperation>({
      {CompositeOperation::Replace, web::css::KeywordId::Replace},
      {CompositeOperation::Add, web::css::KeywordId::Add},
      {CompositeOperation::Accumulate, web::css::KeywordId::Accumulate},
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

  consteval auto EnumKeywords(StyleWritingMode) noexcept
  {
    return css::KeywordTable<StyleWritingMode>({
      {StyleWritingMode::HorizontalTb, css::KeywordId::HorizontalTb},
      {StyleWritingMode::SidewaysLr, css::KeywordId::SidewaysLr},
      {StyleWritingMode::SidewaysRl, css::KeywordId::SidewaysRl},
      {StyleWritingMode::VerticalLr, css::KeywordId::VerticalLr},
      {StyleWritingMode::VerticalRl, css::KeywordId::VerticalRl},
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

  consteval auto EnumKeywords(TextSpacingTrim::TrimType) noexcept
  {
    return css::KeywordTable<TextSpacingTrim::TrimType>({
      {TextSpacingTrim::TrimType::SpaceAll, css::KeywordId::SpaceAll},
      {TextSpacingTrim::TrimType::TrimAll, css::KeywordId::TrimAll},
      {TextSpacingTrim::TrimType::Auto, css::KeywordId::Auto},
    });
  }
}
