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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief The `cursor` keywords: which platform cursor to show over a box.
  // <'cursor'> = [ [ <url> | <url-set> ] [<x> <y>]? ]#? <cursor-predefined>
  // https://drafts.csswg.org/css-ui-4/#propdef-cursor
  enum class CursorType : uint8
  {
    // The following must match the order in css-value-keywords.in.
    Auto,
    Default,
    // None
    ContextMenu,
    Help,
    Pointer,
    Progress,
    Wait,
    Cell,
    Crosshair,
    Text,
    VerticalText,
    Alias,
    // Copy
    Move,
    NoDrop,
    NotAllowed,
    Grab,
    Grabbing,
    EResize,
    NResize,
    NEResize,
    NWResize,
    SResize,
    SEResize,
    SWResize,
    WResize,
    EWResize,
    NSResize,
    NESWResize,
    NWSEResize,
    ColumnResize,
    RowResize,
    AllScroll,
    ZoomIn,
    ZoomOut,
    // The following are handled as exceptions so don't need to match.
    Copy,
    None,
  };

  consteval CursorType MaxEnumValue(CursorType) noexcept
  {
    return CursorType::None;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::CursorType e) noexcept
  {
    switch (e)
    {
      case css::computed::CursorType::Auto:         return css::ValueId::Auto;
      case css::computed::CursorType::Default:      return css::ValueId::Default;
      case css::computed::CursorType::None:         return css::ValueId::None;
      case css::computed::CursorType::ContextMenu:  return css::ValueId::ContextMenu;
      case css::computed::CursorType::Help:         return css::ValueId::Help;
      case css::computed::CursorType::Pointer:      return css::ValueId::Pointer;
      case css::computed::CursorType::Progress:     return css::ValueId::Progress;
      case css::computed::CursorType::Wait:         return css::ValueId::Wait;
      case css::computed::CursorType::Cell:         return css::ValueId::Cell;
      case css::computed::CursorType::Crosshair:    return css::ValueId::Crosshair;
      case css::computed::CursorType::Text:         return css::ValueId::Text;
      case css::computed::CursorType::VerticalText: return css::ValueId::VerticalText;
      case css::computed::CursorType::Alias:        return css::ValueId::Alias;
      case css::computed::CursorType::Copy:         return css::ValueId::Copy;
      case css::computed::CursorType::Move:         return css::ValueId::Move;
      case css::computed::CursorType::NoDrop:       return css::ValueId::NoDrop;
      case css::computed::CursorType::NotAllowed:   return css::ValueId::NotAllowed;
      case css::computed::CursorType::Grab:         return css::ValueId::Grab;
      case css::computed::CursorType::Grabbing:     return css::ValueId::Grabbing;
      case css::computed::CursorType::EResize:      return css::ValueId::EResize;
      case css::computed::CursorType::NResize:      return css::ValueId::NResize;
      case css::computed::CursorType::NEResize:     return css::ValueId::NeResize;
      case css::computed::CursorType::NWResize:     return css::ValueId::NwResize;
      case css::computed::CursorType::SResize:      return css::ValueId::SResize;
      case css::computed::CursorType::SEResize:     return css::ValueId::SeResize;
      case css::computed::CursorType::SWResize:     return css::ValueId::SwResize;
      case css::computed::CursorType::WResize:      return css::ValueId::WResize;
      case css::computed::CursorType::EWResize:     return css::ValueId::EwResize;
      case css::computed::CursorType::NSResize:     return css::ValueId::NsResize;
      case css::computed::CursorType::NESWResize:   return css::ValueId::NeswResize;
      case css::computed::CursorType::NWSEResize:   return css::ValueId::NwseResize;
      case css::computed::CursorType::ColumnResize: return css::ValueId::ColResize;
      case css::computed::CursorType::RowResize:    return css::ValueId::RowResize;
      case css::computed::CursorType::AllScroll:    return css::ValueId::AllScroll;
      case css::computed::CursorType::ZoomIn:       return css::ValueId::ZoomIn;
      case css::computed::CursorType::ZoomOut:      return css::ValueId::ZoomOut;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::CursorType FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Copy: return css::computed::CursorType::Copy;
      case css::ValueId::None: return css::computed::CursorType::None;
      default:
        return static_cast<css::computed::CursorType>(static_cast<uint16>(valueID)
                                                      - static_cast<uint16>(css::ValueId::Auto));
    }
  }
}
