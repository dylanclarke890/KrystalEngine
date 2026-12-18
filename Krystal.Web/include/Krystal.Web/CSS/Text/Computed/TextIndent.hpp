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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Text/Specified/TextIndent.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::computed
{
  using TextIndentLength = computed::LengthPercentage<All>;

  /// @see https://drafts.csswg.org/css-text-3/#propdef-text-indent
  struct TextIndent
  {
    TextIndent(UnitConstant<LengthUnit::Px> constant) noexcept : Length {constant}
    {
    }

    TextIndent(UnitConstant<PercentageUnit::Percentage> constant) noexcept : Length {constant}
    {
    }

    TextIndent(TextIndentLength &&length) noexcept : Length {krys::move(length)}
    {
    }

    TextIndent(TextIndentLength &&length, keywords::Hanging hanging) noexcept
        : Length {krys::move(length)}, Hanging {hanging}
    {
    }

    TextIndent(TextIndentLength &&length, keywords::EachLine eachLine) noexcept
        : Length {krys::move(length)}, EachLine {eachLine}
    {
    }

    TextIndent(TextIndentLength &&length, Maybe<keywords::Hanging> hanging,
               Maybe<keywords::EachLine> eachLine) noexcept
        : Length {krys::move(length)}, Hanging {hanging}, EachLine {eachLine}
    {
    }

    TextIndentLength Length;
    Maybe<keywords::Hanging> Hanging;
    Maybe<keywords::EachLine> EachLine;

    KRYS_NODISCARD bool operator==(const TextIndent &) const noexcept = default;
  };

  KRYS_NODISCARD inline TextIndent InitialTextIndent() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::TextIndent> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::TextIndent>
  {
    KRYS_NODISCARD computed::TextIndent operator()(const specified::TextIndent &,
                                                   const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::TextIndent>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::TextIndent &, const computed::TextIndent &) noexcept;

    KRYS_NODISCARD computed::TextIndent operator()(const computed::TextIndent &, const computed::TextIndent &,
                                                   const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::TextIndent>
      : TupleShape<&computed::TextIndent::Length, &computed::TextIndent::Hanging,
                   &computed::TextIndent::EachLine>
  {
  };
}
