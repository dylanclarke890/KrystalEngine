/*
 * Copyright (C) 2006 Nikolas Zimmermann <zimmermann@kde.org>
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

#include "Krystal.Web/SVG/GradientAttributes.hpp"
#include "Krystal.Web/SVG/Length.hpp"

namespace krys::web::svg
{
  /// @brief A linear gradient's attributes, collected from it and the gradients it references.
  struct LinearGradientAttributes : GradientAttributes
  {
  private:
    // Properties
    svg::Length _x1;
    svg::Length _y1;
    svg::Length _x2 {svg::LengthDirection::Horizontal, u8"100%"};
    svg::Length _y2;

    // Property states
    bool _x1Set : 1 {false};
    bool _y1Set : 1 {false};
    bool _x2Set : 1 {false};
    bool _y2Set : 1 {false};

  public:
    KRYS_NODISCARD svg::Length X1() const noexcept
    {
      return _x1;
    }

    KRYS_NODISCARD svg::Length Y1() const noexcept
    {
      return _y1;
    }

    KRYS_NODISCARD svg::Length X2() const noexcept
    {
      return _x2;
    }

    KRYS_NODISCARD svg::Length Y2() const noexcept
    {
      return _y2;
    }

    void SetX1(svg::Length value) noexcept
    {
      _x1 = krys::move(value);
      _x1Set = true;
    }

    void SetY1(svg::Length value) noexcept
    {
      _y1 = krys::move(value);
      _y1Set = true;
    }

    void SetX2(svg::Length value) noexcept
    {
      _x2 = krys::move(value);
      _x2Set = true;
    }

    void SetY2(svg::Length value) noexcept
    {
      _y2 = krys::move(value);
      _y2Set = true;
    }

    KRYS_NODISCARD bool HasX1() const noexcept
    {
      return _x1Set;
    }

    KRYS_NODISCARD bool HasY1() const noexcept
    {
      return _y1Set;
    }

    KRYS_NODISCARD bool HasX2() const noexcept
    {
      return _x2Set;
    }

    KRYS_NODISCARD bool HasY2() const noexcept
    {
      return _y2Set;
    }
  };
}
