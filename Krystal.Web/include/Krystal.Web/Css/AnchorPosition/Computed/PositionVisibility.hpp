/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionVisibility.hpp"
#include "Krystal.Web/Css/Values/Generic/EnumSetOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::computed
{
  // <'position-visibility'> = always | [ anchors-valid || anchors-visible || no-overflow ]
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-visibility

  enum class PositionVisibilityValue : uint8
  {
    AnchorsValid,
    AnchorsVisible,
    NoOverflow,
  };

  consteval auto EnumKeywords(PositionVisibilityValue) noexcept
  {
    return KeywordTable<PositionVisibilityValue>({
      {PositionVisibilityValue::AnchorsValid, ValueId::AnchorsValid},
      {PositionVisibilityValue::AnchorsVisible, ValueId::AnchorsVisible},
      {PositionVisibilityValue::NoOverflow, ValueId::NoOverflow},
    });
  }

  struct PositionVisibility : EnumSetOrKeyword<PositionVisibility, PositionVisibilityValue, keywords::Always>
  {
    using Base::Base;

    KRYS_NODISCARD constexpr bool IsAlways() const noexcept
    {
      return IsKeyword();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::PositionVisibility>
  {
    KRYS_NODISCARD computed::PositionVisibility operator()(const specified::PositionVisibility &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::PositionVisibility)

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr PositionVisibility InitialPositionVisibility() noexcept
  {
    return PositionVisibilityValue::AnchorsVisible;
  }
}
