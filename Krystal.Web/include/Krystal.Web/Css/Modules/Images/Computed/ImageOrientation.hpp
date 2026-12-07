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

#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::img
{
  struct ImageOrientation;
}

namespace krys::web::css::computed
{
  // <'image-orientation'> = from-image | none | [ <angle> || flip ]
  // FIXME: Add support for `[ <angle> || flip ]`.
  // https://drafts.csswg.org/css-images-3/#propdef-image-orientation
  enum class ImageOrientation : bool
  {
    FromImage,
    None,
  };
}

namespace krys::web::style
{
  // MARK: - Platform

  template <>
  struct ToPlatform<css::computed::ImageOrientation>
  {
    KRYS_NODISCARD img::ImageOrientation operator()(css::computed::ImageOrientation) noexcept;
  };
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::ImageOrientation
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(FromImage) CASE(None)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
