/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2017 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageSource.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageWidth.hpp"

namespace krys::web::css::computed
{
  // <'border-image'> = <'border-image-source'> || <'border-image-slice'> [ / <'border-image-width'> | /
  // <'border-image-width'>? / <'border-image-outset'> ]? || <'border-image-repeat'>
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image
  struct BorderImage
  {
    BorderImageSource Source;
    BorderImageSlice Slice;
    BorderImageWidth Width;
    BorderImageOutset Outset;
    BorderImageRepeat Repeat;

    BorderImage() noexcept;

    BorderImage(BorderImageSource &&, BorderImageSlice &&, BorderImageWidth &&, BorderImageOutset &&,
                BorderImageRepeat &&) noexcept;

    KRYS_NODISCARD bool operator==(const BorderImage &) const noexcept = default;
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueCreation<css::computed::BorderImage>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::BorderImage &) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::BorderImage>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::BorderImage &) noexcept;
  };
}
