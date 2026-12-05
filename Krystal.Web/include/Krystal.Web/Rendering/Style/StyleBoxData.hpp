/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003, 2005, 2006, 2007, 2008 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/CSS2/Computed/ZIndex.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/MaximumSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"

namespace krys::web
{
  class StyleBoxData : public RefCounted<StyleBoxData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleBoxData> Create() noexcept
    {
      return AdoptRef(*new StyleBoxData);
    }

    KRYS_NODISCARD Ref<StyleBoxData> Copy() const noexcept;

    bool operator==(const StyleBoxData &) const noexcept;

    css::computed::PreferredSize Width;
    css::computed::PreferredSize Height;

    css::computed::MinimumSize MinWidth;
    css::computed::MinimumSize MinHeight;

    css::computed::MaximumSize MaxWidth;
    css::computed::MaximumSize MaxHeight;

    css::computed::VerticalAlign VerticalAlign;

    uint8 HasAutoSpecifiedZIndex : 1;
    uint8 HasAutoUsedZIndex : 1;
    uint8 BoxSizing : 1 {static_cast<uint8>(css::computed::BoxSizing::ContentBox)};
    uint8 BoxDecorationBreak : 1 {static_cast<uint8>(css::computed::BoxDecorationBreak::Slice)};

    css::computed::ZIndex::Value SpecifiedZIndexValue;
    css::computed::ZIndex::Value UsedZIndexValue;

    KRYS_NODISCARD css::computed::ZIndex SpecifiedZIndex() const noexcept
    {
      return {static_cast<bool>(HasAutoSpecifiedZIndex), SpecifiedZIndexValue};
    }

    KRYS_NODISCARD css::computed::ZIndex UsedZIndex() const noexcept
    {
      return {static_cast<bool>(HasAutoUsedZIndex), UsedZIndexValue};
    }

  private:
    StyleBoxData() noexcept;

    StyleBoxData(const StyleBoxData &) noexcept;
  };
}
