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

#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

// Whether containment applies to an element's box, which depends on the element (replaced elements, relevance
// to the user) as well as its style. Kept apart from the getters so that the style headers don't depend on
// the DOM.
namespace krys::web
{
  KRYS_NODISCARD inline bool ShouldApplyLayoutContainment(const RenderStyle &style,
                                                          const Element &element) noexcept
  {
    // content-visibility hidden and auto turns on layout containment.
    auto hasContainment = style.UsedContain().Contains(css::computed::ContainValue::Layout)
                          || style.ContentVisibility() == css::computed::ContentVisibility::Hidden
                          || style.ContentVisibility() == css::computed::ContentVisibility::Auto;
    if (!hasContainment)
    {
      return false;
    }
    // Giving an element layout containment has no effect if any of the following are true:
    //   if the element does not generate a principal box (as is the case with display: contents or display:
    //   none) if its principal box is an internal table box other than table-cell if its principal box is an
    //   internal ruby box or a non-atomic inline-level box
    if (style.Display() == css::computed::Display::None
        || style.Display() == css::computed::Display::Contents)
    {
      return false;
    }
    if (style.IsInternalTableBox() && style.Display() != css::computed::Display::TableCell)
    {
      return false;
    }
    if (style.IsRubyContainerOrInternalRubyBox()
        || (style.Display() == css::computed::Display::Inline && !element.IsReplaced(&style)))
    {
      return false;
    }
    return true;
  }

  KRYS_NODISCARD inline bool ShouldApplySizeContainment(const RenderStyle &style,
                                                        const Element &element) noexcept
  {
    auto hasContainment =
      style.UsedContain().Contains(css::computed::ContainValue::Size)
      || style.ContentVisibility() == css::computed::ContentVisibility::Hidden
      || (style.ContentVisibility() == css::computed::ContentVisibility::Auto && !element.IsRelevantToUser());
    if (!hasContainment)
    {
      return false;
    }
    // Giving an element size containment has no effect if any of the following are true:
    //   if the element does not generate a principal box (as is the case with display: contents or display:
    //   none) if its inner display type is table if its principal box is an internal table box if its
    //   principal box is an internal ruby box or a non-atomic inline-level box
    if (style.Display() == css::computed::Display::None
        || style.Display() == css::computed::Display::Contents)
    {
      return false;
    }
    if (style.Display() == css::computed::Display::Table
        || style.Display() == css::computed::Display::InlineTable)
    {
      return false;
    }
    if (style.IsInternalTableBox())
    {
      return false;
    }
    if (style.IsRubyContainerOrInternalRubyBox()
        || (style.Display() == css::computed::Display::Inline && !element.IsReplaced(&style)))
    {
      return false;
    }
    return true;
  }

  KRYS_NODISCARD inline bool ShouldApplyInlineSizeContainment(const RenderStyle &style,
                                                              const Element &element) noexcept
  {
    if (!style.UsedContain().Contains(css::computed::ContainValue::InlineSize))
    {
      return false;
    }
    // Giving an element inline-size containment has no effect if any of the following are true:
    //   if the element does not generate a principal box (as is the case with display: contents or display:
    //   none) if its inner display type is table if its principal box is an internal table box if its
    //   principal box is an internal ruby box or a non-atomic inline-level box
    if (style.Display() == css::computed::Display::None
        || style.Display() == css::computed::Display::Contents)
    {
      return false;
    }
    if (style.Display() == css::computed::Display::Table
        || style.Display() == css::computed::Display::InlineTable)
    {
      return false;
    }
    if (style.IsInternalTableBox())
    {
      return false;
    }
    if (style.IsRubyContainerOrInternalRubyBox()
        || (style.Display() == css::computed::Display::Inline && !element.IsReplaced(&style)))
    {
      return false;
    }
    return true;
  }

  KRYS_NODISCARD inline bool ShouldApplyStyleContainment(const RenderStyle &style, const Element &) noexcept
  {
    // content-visibility hidden and auto turns on style containment.
    return style.UsedContain().Contains(css::computed::ContainValue::Style)
           || style.ContentVisibility() == css::computed::ContentVisibility::Hidden
           || style.ContentVisibility() == css::computed::ContentVisibility::Auto;
  }

  KRYS_NODISCARD inline bool ShouldApplyPaintContainment(const RenderStyle &style,
                                                         const Element &element) noexcept
  {
    // content-visibility hidden and auto turns on paint containment.
    auto hasContainment = style.UsedContain().Contains(css::computed::ContainValue::Paint)
                          || style.ContentVisibility() == css::computed::ContentVisibility::Hidden
                          || style.ContentVisibility() == css::computed::ContentVisibility::Auto;
    if (!hasContainment)
    {
      return false;
    }
    // Giving an element paint containment has no effect if any of the following are true:
    //   if the element does not generate a principal box (as is the case with display: contents or display:
    //   none) if its principal box is an internal table box other than table-cell if its principal box is an
    //   internal ruby box or a non-atomic inline-level box
    if (style.Display() == css::computed::Display::None
        || style.Display() == css::computed::Display::Contents)
    {
      return false;
    }
    if (style.IsInternalTableBox() && style.Display() != css::computed::Display::TableCell)
    {
      return false;
    }
    if (style.IsRubyContainerOrInternalRubyBox()
        || (style.Display() == css::computed::Display::Inline && !element.IsReplaced(&style)))
    {
      return false;
    }
    return true;
  }

  KRYS_NODISCARD inline bool IsSkippedContentRoot(const RenderStyle &style, const Element &element) noexcept
  {
    if (!ShouldApplySizeContainment(style, element))
    {
      return false;
    }

    switch (style.ContentVisibility())
    {
      case css::computed::ContentVisibility::Visible: return false;
      case css::computed::ContentVisibility::Hidden:  return true;
      case css::computed::ContentVisibility::Auto:    return !element.IsRelevantToUser();
    }
    krys_debug_assert(false);
    return false;
  }
}
