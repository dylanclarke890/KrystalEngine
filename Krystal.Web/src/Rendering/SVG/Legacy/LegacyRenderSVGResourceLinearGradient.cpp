/*
 * Copyright (C) 2006 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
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

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceLinearGradient.hpp"
#include "Krystal.Web/SVG/Elements/SVGLinearGradientElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web
{
  LegacyRenderSVGResourceLinearGradient::LegacyRenderSVGResourceLinearGradient(
    SVGLinearGradientElement &element, css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGResourceGradient(Type::LegacySVGResourceLinearGradient, element, krys::move(style))
  {
  }

  LegacyRenderSVGResourceLinearGradient::~LegacyRenderSVGResourceLinearGradient() noexcept = default;

  SVGLinearGradientElement &LegacyRenderSVGResourceLinearGradient::LinearGradientElement() const noexcept
  {
    return Downcast<SVGLinearGradientElement>(LegacyRenderSVGResourceGradient::GradientElement());
  }

  bool LegacyRenderSVGResourceLinearGradient::CollectGradientAttributes() noexcept
  {
    _attributes = svg::LinearGradientAttributes();
    return LinearGradientElement().CollectGradientAttributes(_attributes);
  }

  PointF LegacyRenderSVGResourceLinearGradient::StartPoint(
    const svg::LinearGradientAttributes &attributes) const noexcept
  {
    return svg::LengthContext::ResolvePoint(&LinearGradientElement(), attributes.GradientUnits(),
                                            attributes.X1(), attributes.Y1());
  }

  PointF LegacyRenderSVGResourceLinearGradient::EndPoint(
    const svg::LinearGradientAttributes &attributes) const noexcept
  {
    return svg::LengthContext::ResolvePoint(&LinearGradientElement(), attributes.GradientUnits(),
                                            attributes.X2(), attributes.Y2());
  }

  Ref<Gradient> LegacyRenderSVGResourceLinearGradient::BuildGradient() const noexcept
  {
    return Gradient::Create(
      {.Shape = LinearGradient {StartPoint(_attributes), EndPoint(_attributes)},
       .Stops = _attributes.Stops(),
       .Spread = PlatformSpreadMethodFromSVGType(_attributes.SpreadMethod()),
       .Interpolation = {.ColourSpace = ColourInterpolationMethod::SRGB {},
                         .AlphaPremultiplication = AlphaPremultiplication::Unpremultiplied}});
  }
}
