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
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The `cursor` keywords: which platform cursor to show over a box.
  // <'cursor'> = [ [ <url> | <url-set> ] [<x> <y>]? ]#? <cursor-predefined>
  // https://drafts.csswg.org/css-ui-4/#propdef-cursor
  enum class CursorType : uint8
  {
    Auto,
    Default,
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
    Copy,
    None,
  };

  consteval CursorType MaxEnumValue(CursorType) noexcept
  {
    return CursorType::None;
  }

  consteval auto EnumKeywords(CursorType) noexcept
  {
    return KeywordTable<CursorType>({
      {CursorType::Auto, KeywordId::Auto},
      {CursorType::Default, KeywordId::Default},
      {CursorType::ContextMenu, KeywordId::ContextMenu},
      {CursorType::Help, KeywordId::Help},
      {CursorType::Pointer, KeywordId::Pointer},
      {CursorType::Progress, KeywordId::Progress},
      {CursorType::Wait, KeywordId::Wait},
      {CursorType::Cell, KeywordId::Cell},
      {CursorType::Crosshair, KeywordId::Crosshair},
      {CursorType::Text, KeywordId::Text},
      {CursorType::VerticalText, KeywordId::VerticalText},
      {CursorType::Alias, KeywordId::Alias},
      {CursorType::Move, KeywordId::Move},
      {CursorType::NoDrop, KeywordId::NoDrop},
      {CursorType::NotAllowed, KeywordId::NotAllowed},
      {CursorType::Grab, KeywordId::Grab},
      {CursorType::Grabbing, KeywordId::Grabbing},
      {CursorType::EResize, KeywordId::EResize},
      {CursorType::NResize, KeywordId::NResize},
      {CursorType::NEResize, KeywordId::NeResize},
      {CursorType::NWResize, KeywordId::NwResize},
      {CursorType::SResize, KeywordId::SResize},
      {CursorType::SEResize, KeywordId::SeResize},
      {CursorType::SWResize, KeywordId::SwResize},
      {CursorType::WResize, KeywordId::WResize},
      {CursorType::EWResize, KeywordId::EwResize},
      {CursorType::NSResize, KeywordId::NsResize},
      {CursorType::NESWResize, KeywordId::NeswResize},
      {CursorType::NWSEResize, KeywordId::NwseResize},
      {CursorType::ColumnResize, KeywordId::ColResize},
      {CursorType::RowResize, KeywordId::RowResize},
      {CursorType::AllScroll, KeywordId::AllScroll},
      {CursorType::ZoomIn, KeywordId::ZoomIn},
      {CursorType::ZoomOut, KeywordId::ZoomOut},
      {CursorType::Copy, KeywordId::Copy},
      {CursorType::None, KeywordId::None},
    });
  }
}
