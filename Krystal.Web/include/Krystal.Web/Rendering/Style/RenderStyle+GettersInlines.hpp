/**
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2000 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 * Copyright (C) 2014-2021 Google Inc. All rights reserved.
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
 */

#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web
{
  // MARK: logical aggregate border values

  inline const css::computed::BorderSide &RenderStyle::BorderBefore() const noexcept
  {
    return BorderBefore(GetWritingMode());
  }

  inline const css::computed::BorderSide &RenderStyle::BorderAfter() const noexcept
  {
    return BorderAfter(GetWritingMode());
  }

  inline const css::computed::BorderSide &RenderStyle::BorderStart() const noexcept
  {
    return BorderStart(GetWritingMode());
  }

  inline const css::computed::BorderSide &RenderStyle::BorderEnd() const noexcept
  {
    return BorderEnd(GetWritingMode());
  }

  // MARK: logical aspect-ratio values

  inline css::computed::Number<css::NonNegative> RenderStyle::AspectRatioLogicalHeight() const noexcept
  {
    return GetWritingMode().IsHorizontal() ? AspectRatio().Height() : AspectRatio().Width();
  }

  inline css::computed::Number<css::NonNegative> RenderStyle::AspectRatioLogicalWidth() const noexcept
  {
    return GetWritingMode().IsHorizontal() ? AspectRatio().Width() : AspectRatio().Height();
  }

  inline double RenderStyle::LogicalAspectRatio() const noexcept
  {
    auto ratio = AspectRatio().TryRatio();
    krys_debug_assert(ratio);

    if (GetWritingMode().IsHorizontal())
    {
      return ratio->Numerator.Value / ratio->Denominator.Value;
    }
    return ratio->Denominator.Value / ratio->Numerator.Value;
  }

  inline css::computed::BoxSizing RenderStyle::BoxSizingForAspectRatio() const noexcept
  {
    return AspectRatio().IsAutoAndRatio() ? css::computed::BoxSizing::ContentBox : BoxSizing();
  }

  // MARK: logical grid values

  inline const css::computed::GapGutter &
    RenderStyle::Gap(css::GridTrackSizingDirection direction) const noexcept
  {
    return direction == css::GridTrackSizingDirection::Columns ? ColumnGap() : RowGap();
  }

  inline const css::computed::GridTrackSizes &
    RenderStyle::GridAutoList(css::GridTrackSizingDirection direction) const noexcept
  {
    return direction == css::GridTrackSizingDirection::Columns ? GridAutoColumns() : GridAutoRows();
  }

  inline const css::computed::GridPosition &
    RenderStyle::GridItemEnd(css::GridTrackSizingDirection direction) const noexcept
  {
    return direction == css::GridTrackSizingDirection::Columns ? GridItemColumnEnd() : GridItemRowEnd();
  }

  inline const css::computed::GridPosition &
    RenderStyle::GridItemStart(css::GridTrackSizingDirection direction) const noexcept
  {
    return direction == css::GridTrackSizingDirection::Columns ? GridItemColumnStart() : GridItemRowStart();
  }

  inline const css::computed::GridTemplateList &
    RenderStyle::GridTemplateList(css::GridTrackSizingDirection direction) const noexcept
  {
    return direction == css::GridTrackSizingDirection::Columns ? GridTemplateColumns() : GridTemplateRows();
  }
}
