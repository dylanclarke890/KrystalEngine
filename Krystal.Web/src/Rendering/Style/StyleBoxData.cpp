/*
 * Copyright (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2004, 2005, 2006, 2007, 2008 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Style/StyleBoxData.hpp"

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"

namespace krys::web
{
  StyleBoxData::StyleBoxData() noexcept
      : Width(css::ComputedStyle::InitialWidth()), Height(css::ComputedStyle::InitialHeight()),
        MinWidth(css::ComputedStyle::InitialMinWidth()), MinHeight(css::ComputedStyle::InitialMinHeight()),
        MaxWidth(css::ComputedStyle::InitialMaxWidth()), MaxHeight(css::ComputedStyle::InitialMaxHeight()),
        VerticalAlign(css::ComputedStyle::InitialVerticalAlign()),
        HasAutoSpecifiedZIndex(static_cast<uint8>(css::ComputedStyle::InitialSpecifiedZIndex()._isAuto)),
        HasAutoUsedZIndex(static_cast<uint8>(css::ComputedStyle::InitialUsedZIndex()._isAuto)),

        SpecifiedZIndexValue(css::ComputedStyle::InitialSpecifiedZIndex()._value),
        UsedZIndexValue(css::ComputedStyle::InitialUsedZIndex()._value)
  {
  }

  inline StyleBoxData::StyleBoxData(const StyleBoxData &o) noexcept
      : Width(o.Width), Height(o.Height), MinWidth(o.MinWidth), MinHeight(o.MinHeight), MaxWidth(o.MaxWidth),
        MaxHeight(o.MaxHeight), VerticalAlign(o.VerticalAlign),
        HasAutoSpecifiedZIndex(o.HasAutoSpecifiedZIndex), HasAutoUsedZIndex(o.HasAutoUsedZIndex),
        BoxSizing(o.BoxSizing), BoxDecorationBreak(o.BoxDecorationBreak),
        SpecifiedZIndexValue(o.SpecifiedZIndexValue), UsedZIndexValue(o.UsedZIndexValue)
  {
  }

  Ref<StyleBoxData> StyleBoxData::Copy() const noexcept
  {
    return AdoptRef(*new StyleBoxData(*this));
  }

  bool StyleBoxData::operator==(const StyleBoxData &o) const noexcept
  {
    return Width == o.Width && Height == o.Height && MinWidth == o.MinWidth && MinHeight == o.MinHeight
           && MaxWidth == o.MaxWidth && MaxHeight == o.MaxHeight && VerticalAlign == o.VerticalAlign
           && UsedZIndexValue == o.UsedZIndexValue && HasAutoUsedZIndex == o.HasAutoUsedZIndex
           && BoxSizing == o.BoxSizing && BoxDecorationBreak == o.BoxDecorationBreak
           && SpecifiedZIndexValue == o.SpecifiedZIndexValue
           && HasAutoSpecifiedZIndex == o.HasAutoSpecifiedZIndex;
  }
}
