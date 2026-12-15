/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Specified/Types/ColorSchemeName.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AllOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The names of the colour schemes an element supports, most preferred first, and whether it
  /// forbids the user agent from overriding them.
  /// @grammar [ light | dark | <custom-ident> ]+ && only?
  /// @see https://drafts.csswg.org/css-color-adjust-1/#propdef-color-scheme
  struct ColorSchemeNames : AllOf<SpaceSeparated<SmallList<ColorSchemeName, 0>>, Maybe<keywords::Only>>
  {
    using AllOf::AllOf;
  };
}

namespace krys
{
  /// @brief Empty with no names, which a parsed value always has.
  template <>
  struct MarkableTraits<web::css::specified::ColorSchemeNames>
  {
    KRYS_NODISCARD static bool IsEmptyValue(const web::css::specified::ColorSchemeNames &names) noexcept
    {
      return names.Get<0>()->empty();
    }

    KRYS_NODISCARD static web::css::specified::ColorSchemeNames EmptyValue() noexcept
    {
      return {{}, null};
    }
  };
}
