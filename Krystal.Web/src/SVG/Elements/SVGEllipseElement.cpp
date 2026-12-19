/*
 * Copyright (C) 2004, 2005, 2006, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2018-2019 Apple Inc. All rights reserved.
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

#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGEllipse.hpp"
#include "Krystal.Web/SVG/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGEllipseElement::SVGEllipseElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), SVGElementInterface::Ellipse),
        _cx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _cy(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _rx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _ry(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_cx>(SVGNames::CxAttr());
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_cy>(SVGNames::CyAttr());
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_rx>(SVGNames::RxAttr());
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_ry>(SVGNames::RyAttr());
    }
  }

  void SVGEllipseElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                           Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});

    if (name == SVGNames::CxAttr())
    {
      _cx->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::CyAttr())
    {
      _cy->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::RxAttr())
    {
      _rx->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string, svg::NegativeLengths::Forbid));
    }
    else if (name == SVGNames::RyAttr())
    {
      _ry->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Vertical, string, svg::NegativeLengths::Forbid));
    }

    SVGGeometryElement::AttributeChanged(name, oldValue, value);
  }

  void SVGEllipseElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      SetPresentationalHintStyleIsDirty();
      return;
    }

    SVGGeometryElement::SVGAttributeChanged(attributeName);
  }

  RenderPtr<RenderElement> SVGEllipseElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGEllipse>(*this, krys::move(style));
  }
}
