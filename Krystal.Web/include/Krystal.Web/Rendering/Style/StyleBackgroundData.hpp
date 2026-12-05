/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2017 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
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

#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Rendering/Style/OutlineValue.hpp"

namespace krys::web
{
  class StyleBackgroundData : public RefCounted<StyleBackgroundData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleBackgroundData> Create() noexcept
    {
      return AdoptRef(*new StyleBackgroundData);
    }

    KRYS_NODISCARD Ref<StyleBackgroundData> Copy() const noexcept;

    bool operator==(const StyleBackgroundData &) const noexcept;

    css::computed::BackgroundLayers Background;
    css::computed::Color BackgroundColor;
    OutlineValue Outline;

    KRYS_NODISCARD bool ContainsCurrentColor() const noexcept;

  private:
    StyleBackgroundData() noexcept;

    StyleBackgroundData(const StyleBackgroundData &) noexcept;
  };
}
