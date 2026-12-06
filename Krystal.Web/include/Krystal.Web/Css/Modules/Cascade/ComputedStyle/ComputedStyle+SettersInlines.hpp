/**
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2000 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"

#define KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP 1
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyleProperties+SettersInlines.hpp"
#undef KRYS_COMPUTED_STYLE_PROPERTIES_SETTERS_INLINES_INCLUDE_TRAP

namespace krys::web::style
{
  // MARK: - Non-property setters

  inline void ComputedStyle::InheritColumnPropertiesFrom(const ComputedStyle &parent) noexcept
  {
    _nonInheritedData.Access().MiscData.Access().MultiCol = parent._nonInheritedData->MiscData->MultiCol;
  }

  // MARK: - Style adjustment utilities

  inline void ComputedStyle::AddToTextDecorationLineInEffect(css::computed::TextDecorationLine value) noexcept
  {
    _inheritedFlags.TextDecorationLineInEffect = TextDecorationLineInEffect().AddOrReplaceIfNotNone(value);
  }

  inline void ComputedStyle::ContainIntrinsicWidthAddAuto() noexcept
  {
    SetContainIntrinsicWidth(ContainIntrinsicWidth().AddingAuto());
  }

  inline void ComputedStyle::ContainIntrinsicHeightAddAuto() noexcept
  {
    SetContainIntrinsicHeight(ContainIntrinsicHeight().AddingAuto());
  }

  inline void
    ComputedStyle::SetGridAutoFlowDirection(css::computed::GridAutoFlow::Direction direction) noexcept
  {
    if (_nonInheritedData->RareData->Grid->GridAutoFlow.GetDirection() != direction)
    {
      _nonInheritedData.Access().RareData.Access().Grid.Access().GridAutoFlow.SetDirection(direction);
    }
  }

  inline void ComputedStyle::ResetBorderBottom() noexcept
  {
    SetBorderBottom(BorderValue {});
  }

  inline void ComputedStyle::ResetBorderLeft() noexcept
  {
    SetBorderLeft(BorderValue {});
  }

  inline void ComputedStyle::ResetBorderRight() noexcept
  {
    SetBorderRight(BorderValue {});
  }

  inline void ComputedStyle::ResetBorderTop() noexcept
  {
    SetBorderTop(BorderValue {});
  }

  inline void ComputedStyle::ResetMargin() noexcept
  {
    SetMarginBox(css::computed::MarginBox {0_css_px});
  }

  inline void ComputedStyle::ResetPadding() noexcept
  {
    SetPaddingBox(css::computed::PaddingBox {0_css_px});
  }

  inline void ComputedStyle::ResetBorder() noexcept
  {
    ResetBorderExceptRadius();
    ResetBorderRadius();
  }

  inline void ComputedStyle::ResetBorderExceptRadius() noexcept
  {
    SetBorderImage(css::computed::BorderImage {});
    ResetBorderTop();
    ResetBorderRight();
    ResetBorderBottom();
    ResetBorderLeft();
  }

  inline void ComputedStyle::ResetBorderRadius() noexcept
  {
    SetBorderTopLeftRadius(InitialBorderTopLeftRadius());
    SetBorderTopRightRadius(InitialBorderTopRightRadius());
    SetBorderBottomLeftRadius(InitialBorderBottomLeftRadius());
    SetBorderBottomRightRadius(InitialBorderBottomRightRadius());
  }
}
