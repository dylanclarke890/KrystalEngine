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

#pragma once

#include "Krystal.Maths/CompositeOperation.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/Appearance.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Concepts.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSizeAdjust.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include "Krystal.Web/Text/UnicodeBidi.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

// FIXME: Add specializations of ValueRepresentation for all enums listed in this file.

// Helper to define an enum that still needs a value representation conformance.
#define KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(T)                                           \
  template <>                                                                                                \
  inline constexpr bool EnumHasValueRepresentation<web::T> = false;

namespace krys::web::css
{
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::BorderStyle)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::BreakBetween)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(CSSBoxType)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::CursorType)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::Display)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::FillAttachment)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::FillBox)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(FillRepeat)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::FlexWrap)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::FontSizeAdjust::Metric)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(FontVariantCaps)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(FontVariantPosition)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::ImageRendering)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(Kerning)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(NinePieceImageRule)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::Overflow)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::PositionType)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(RubyPosition)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::ScrollSnapAxis)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::ScrollSnapAxisAlignType)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::ShapeRendering)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(StyleWritingMode)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::Appearance)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(TextCombine)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(TextEmphasisMark)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::TextJustify)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::TextWrapMode)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::TransformStyle3D)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(UnicodeBidi)
  KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE(css::computed::UserSelect)

  // Other modules' types, so not through the macro, which names Krystal.Web's types.
  template <>
  constexpr inline bool EnumHasValueRepresentation<CompositeOperator> = false;
  template <>
  constexpr inline bool EnumHasValueRepresentation<text::TextDirection> = false;
  template <>
  constexpr inline bool EnumHasValueRepresentation<WindRule> = false;
}

#undef KRYS_DEFINE_ENUM_NEEDS_VALUE_REPRESENTATION_CONFORMANCE
