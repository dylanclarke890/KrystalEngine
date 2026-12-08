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

#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Web/Css/Scoping/Computed/ScopedName.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::specified
{
  struct AnchorNames;
}

namespace krys::web::css::computed
{
  // <single-anchor-name> = <custom-ident excluding=none>
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-anchor-name-dashed-ident
  using AnchorName = css::computed::ScopedName;

  // <anchor-name-list> = <single-anchor-name>#
  using AnchorNameList = css::CommaSeparated<FixedList<AnchorName>>;

  // <'anchor-name'> = none | <anchor-name-list>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-name
  struct AnchorNames : css::ListOrNone<AnchorNameList>
  {
    using css::ListOrNone<AnchorNameList>::ListOrNone;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::AnchorNames>
  {
    KRYS_NODISCARD computed::AnchorNames operator()(const specified::AnchorNames &,
                                                    const style::BuilderState &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::AnchorNames)
