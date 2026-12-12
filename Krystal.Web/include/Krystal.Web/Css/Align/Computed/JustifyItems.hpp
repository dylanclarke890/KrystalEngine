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

#include "Krystal.Web/Css/Align/Computed/Internals/SelfAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct JustifyItems;
}

namespace krys::web::css::computed
{
  /// @brief The `justify-self` of a box's children that don't set their own.
  // <'justify-items'> = normal | stretch | <baseline-position>
  //                     | <overflow-position>? [ <self-position> | left | right ]
  //                     | legacy | legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#propdef-justify-items
  // `anchor-center` and `dialog` are added to <self-position> by CSS Anchor Positioning.
  // FIXME: Add support for `dialog`.
  // https://drafts.csswg.org/css-anchor-position-1/#anchor-center
  struct JustifyItems
      : SelfAlignment<KeywordId::Normal, KeywordId::Stretch, KeywordId::Baseline, KeywordId::Center,
                      KeywordId::Start, KeywordId::End, KeywordId::SelfStart, KeywordId::SelfEnd,
                      KeywordId::FlexStart, KeywordId::FlexEnd, KeywordId::Left, KeywordId::Right,
                      KeywordId::AnchorCenter, KeywordId::Legacy>
  {
    using Base::Base;
  };

  static_assert(sizeof(JustifyItems) == 1uz);
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::JustifyItems>
  {
    KRYS_NODISCARD computed::JustifyItems operator()(const specified::JustifyItems &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::JustifyItems)
