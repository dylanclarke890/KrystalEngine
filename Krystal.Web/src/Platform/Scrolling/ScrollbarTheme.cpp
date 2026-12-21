/*
 * Copyright (C) 2011 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Platform/Events/PlatformMouseEvent.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarThemeAdwaita.hpp"

namespace krys::web
{
  ScrollbarTheme &ScrollbarTheme::Theme() noexcept
  {
    static ScrollbarThemeAdwaita theme;
    return theme;
  }

  void ScrollbarTheme::DefaultPaintScrollCorner(ScrollableArea &, GraphicsContext &context,
                                                const RectI &cornerRect) noexcept
  {
    context.FillRect(RectF(cornerRect), Colour::white);
  }

  void ScrollbarTheme::PaintScrollCornerRect(GraphicsContext &context, const RectI &cornerRect,
                                             const Maybe<ScrollbarColor> &) noexcept
  {
    context.FillRect(RectF(cornerRect), Colour::white);
  }

  ScrollbarButtonPressAction ScrollbarTheme::HandleMousePressEvent(Scrollbar &,
                                                                   const PlatformMouseEvent &event,
                                                                   ScrollbarPart pressedPart) noexcept
  {
    if (event.Button() == MouseButton::Right)
    {
      return ScrollbarButtonPressAction::None;
    }
    if (pressedPart == ThumbPart)
    {
      return ScrollbarButtonPressAction::StartDrag;
    }
    return ScrollbarButtonPressAction::Scroll;
  }
}
