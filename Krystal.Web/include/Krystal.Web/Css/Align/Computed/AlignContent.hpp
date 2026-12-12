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

#include "Krystal.Web/Css/Align/Computed/Internals/ContentAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct AlignContent;
}

namespace krys::web::css::computed
{
  /// @brief How a box's content is aligned in the block axis.
  // <'align-content'> = normal | <baseline-position> | <content-distribution>
  //                     | <overflow-position>? <content-position>
  // https://drafts.csswg.org/css-align/#propdef-align-content
  struct AlignContent : ContentAlignment<KeywordId::Normal, KeywordId::Baseline, KeywordId::SpaceBetween,
                                         KeywordId::SpaceAround, KeywordId::SpaceEvenly, KeywordId::Stretch,
                                         KeywordId::Center, KeywordId::Start, KeywordId::End,
                                         KeywordId::FlowStart, KeywordId::FlowEnd>
  {
    using Base::Base;
  };

  static_assert(sizeof(AlignContent) == 1uz);
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::AlignContent> : VariantShape
  {
  };

  template <>
  struct ToComputed<computed::AlignContent>
  {
    KRYS_NODISCARD computed::AlignContent operator()(const specified::AlignContent &) noexcept;
  };
}

