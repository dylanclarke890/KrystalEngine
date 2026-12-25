/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2010 Google Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Borders/Computed/Shadow.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class GraphicsContext;

  /// @brief Paints the box shadows of @p style in @p shadowStyle around or inside the border box @p rect
  /// into @p context at @p deviceScaleFactor, for a box without a renderer, with the sides in
  /// @p closedEdges; @p dirtyRect is the area being painted.
  void PaintBoxShadow(GraphicsContext &context, float deviceScaleFactor, const LayoutRect &rect,
                      const css::ComputedStyle &style, css::computed::ShadowStyle shadowStyle,
                      RectEdges<bool> closedEdges = {true},
                      const LayoutRect &dirtyRect = LayoutRect::InfiniteRect()) noexcept;
}
