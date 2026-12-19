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
  /// @brief A radial gradient's attributes, collected from it and the gradients it references.
  struct RadialGradientAttributes : GradientAttributes
  {
  private:
    // Properties
    svg::Length _cx {svg::LengthDirection::Horizontal, u8"50%"};
    svg::Length _cy {svg::LengthDirection::Vertical, u8"50%"};
    svg::Length _r {svg::LengthDirection::Unspecified, u8"50%"};
    svg::Length _fx;
    svg::Length _fy;
    svg::Length _fr;

    // Property states
    bool _cxSet : 1 {false};
    bool _cySet : 1 {false};
    bool _rSet : 1 {false};
    bool _fxSet : 1 {false};
    bool _fySet : 1 {false};
    bool _frSet : 1 {false};

  public:
    KRYS_NODISCARD svg::Length Cx() const noexcept
    {
      return _cx;
    }

    KRYS_NODISCARD svg::Length Cy() const noexcept
    {
      return _cy;
    }

    KRYS_NODISCARD svg::Length R() const noexcept
    {
      return _r;
    }

    KRYS_NODISCARD svg::Length Fx() const noexcept
    {
      return _fx;
    }

    KRYS_NODISCARD svg::Length Fy() const noexcept
    {
      return _fy;
    }

    KRYS_NODISCARD svg::Length Fr() const noexcept
    {
      return _fr;
    }

    void SetCx(svg::Length value) noexcept
    {
      _cx = krys::move(value);
      _cxSet = true;
    }

    void SetCy(svg::Length value) noexcept
    {
      _cy = krys::move(value);
      _cySet = true;
    }

    void SetR(svg::Length value) noexcept
    {
      _r = krys::move(value);
      _rSet = true;
    }

    void SetFx(svg::Length value) noexcept
    {
      _fx = krys::move(value);
      _fxSet = true;
    }

    void SetFy(svg::Length value) noexcept
    {
      _fy = krys::move(value);
      _fySet = true;
    }

    void SetFr(svg::Length value) noexcept
    {
      _fr = krys::move(value);
      _frSet = true;
    }

    KRYS_NODISCARD bool HasCx() const noexcept
    {
      return _cxSet;
    }

    KRYS_NODISCARD bool HasCy() const noexcept
    {
      return _cySet;
    }

    KRYS_NODISCARD bool HasR() const noexcept
    {
      return _rSet;
    }

    KRYS_NODISCARD bool HasFx() const noexcept
    {
      return _fxSet;
    }

    KRYS_NODISCARD bool HasFy() const noexcept
    {
      return _fySet;
    }

    KRYS_NODISCARD bool HasFr() const noexcept
    {
      return _frSet;
    }
  };
}
