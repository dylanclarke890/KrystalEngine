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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/CSS/Values/Generic/SharedFixedList.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"

namespace krys::web::css
{
  class ComputedStyle;
  class ComputationContext;
}

namespace krys::web::css::specified
{
  struct Cursor;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-ui-4/#typedef-cursor-cursor-image
  struct CursorImage
  {
    Ref<StyleImage> Image;
    PointI HotSpot {-1, -1};

    KRYS_NODISCARD bool operator==(const CursorImage &) const noexcept = default;
  };

  using CursorImageList = CommaSeparated<SharedFixedList<CursorImage>>;

  /// @see https://drafts.csswg.org/css-ui-4/#propdef-cursor
  struct Cursor
  {
    using ImagesType = Maybe<CursorImageList>;

    ImagesType Images;
    CursorType Predefined {CursorType::Auto};

    Cursor(ImagesType &&images, CursorType predefined) noexcept
        : Images {krys::move(images)}, Predefined {predefined}
    {
    }

    Cursor(const ImagesType &images, CursorType predefined) noexcept
        : Images {images}, Predefined {predefined}
    {
    }

    explicit Cursor(CursorType predefined) noexcept : Predefined {predefined}
    {
    }

    // Special constructor for use constructing initial 'auto' value.
    Cursor(keywords::Auto) noexcept
    {
    }

    KRYS_NODISCARD bool operator==(const Cursor &) const noexcept = default;
  };

  KRYS_NODISCARD inline Cursor InitialCursor() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::Cursor> : SerialiseSeparated<ValueSeparator::Comma>
  {
  };

  template <>
  struct ToComputed<computed::Cursor>
  {
    KRYS_NODISCARD computed::Cursor operator()(const specified::Cursor &, ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::CursorImage>
  {
    void operator()(StringBuilder &, const computed::CursorImage &, const ComputedStyle &) noexcept;
  };

  template <>
  struct Shape<computed::Cursor> : TupleShape<&computed::Cursor::Images, &computed::Cursor::Predefined>
  {
  };
}
