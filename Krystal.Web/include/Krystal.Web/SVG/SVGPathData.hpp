/*
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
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

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::svg
{
  class LengthContext;
}

namespace krys::web
{
  class Path;
  class SVGElement;

  /// @brief The path of a shape element (`<circle>`, `<ellipse>`, `<line>`, `<path>`, `<polygon>`,
  /// `<polyline>` or `<rect>`), empty for other elements.
  KRYS_NODISCARD Path PathFromGraphicsElement(const SVGElement &) noexcept;

  /// @brief The path of the shape element @p element with @p style, its lengths resolved with
  /// @p lengthContext. Without a style, only the shapes whose geometry isn't given by properties have one.
  KRYS_NODISCARD Path PathFromShape(const SVGElement &element, const css::ComputedStyle *style,
                                    const svg::LengthContext &lengthContext) noexcept;
}
