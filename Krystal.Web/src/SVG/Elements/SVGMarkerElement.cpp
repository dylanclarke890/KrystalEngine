/*
 * Copyright (C) 2004, 2005, 2006, 2007, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) Research In Motion Limited 2009-2010. All rights reserved.
 * Copyright (C) 2018-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Igalia S.L.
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

#include "Krystal.Web/SVG/Elements/SVGMarkerElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceMarker.hpp"
#include "Krystal.Web/SVG/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGAngle.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGMarkerElement::SVGMarkerElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), SVGElementInterface::Marker),
        SVGFitToViewBox(this), _refX(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _refY(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _markerWidth(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"3")),
        _markerHeight(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"3")),
        _markerUnits(SVGAnimatedEnumeration::Create(this, SVGMarkerUnitsType::StrokeWidth)),
        _orientAngle(SVGAnimatedAngle::Create(this)),
        _orientType(SVGAnimatedOrientType::Create(this, SVGMarkerOrientAngle))
  {
    // Spec: If the markerWidth/markerHeight attribute is not specified, the effect is as if a value of "3"
    // were specified.
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_refX>(SVGNames::RefXAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_refY>(SVGNames::RefYAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_markerWidth>(SVGNames::MarkerWidthAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_markerHeight>(SVGNames::MarkerHeightAttr());
      PropertyRegistry::RegisterProperty<SVGMarkerUnitsType, &SVGMarkerElement::_markerUnits>(
        SVGNames::MarkerUnitsAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_orientAngle, &SVGMarkerElement::_orientType>(
        SVGNames::OrientAttr());
    }
  }

  AffineTransform SVGMarkerElement::ViewBoxToViewTransform(float viewWidth, float viewHeight) const noexcept
  {
    return SVGFitToViewBox::ViewBoxToViewTransform(ViewBox(), PreserveAspectRatio(), viewWidth, viewHeight);
  }

  void SVGMarkerElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                          Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});

    if (name == SVGNames::MarkerUnitsAttr())
    {
      auto propertyValue = SVGPropertyTraits<SVGMarkerUnitsType>::FromString(*this, string);
      if (propertyValue != SVGMarkerUnitsType::Unknown)
      {
        _markerUnits->SetBaseValInternal<SVGMarkerUnitsType>(propertyValue);
      }
      return;
    }
    if (name == SVGNames::OrientAttr())
    {
      auto pair = SVGPropertyTraits<std::pair<svg::Angle, SVGMarkerOrientType>>::FromString(*this, string);
      _orientAngle->SetBaseValInternal(pair.first);
      _orientType->SetBaseValInternal(pair.second);
      return;
    }
    if (name == SVGNames::RefXAttr())
    {
      _refX->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::RefYAttr())
    {
      _refY->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::MarkerWidthAttr())
    {
      _markerWidth->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                                  svg::NegativeLengths::Allow, u8"3"));
    }
    else if (name == SVGNames::MarkerHeightAttr())
    {
      _markerHeight->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                                   svg::NegativeLengths::Allow, u8"3"));
    }

    SVGFitToViewBox::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGMarkerElement::InvalidateMarkerResource() noexcept
  {
    UpdateSVGRendererForElementChange();
  }

  void SVGMarkerElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      if (PropertyRegistry::IsAnimatedLengthAttribute(attributeName))
      {
        UpdateRelativeLengthsInformation();
      }
      // These properties affect the layout of the RenderSVGResourceMarker itself (due to viewBox +
      // overflowClipRect handling).
      if (attributeName == SVGNames::MarkerWidthAttr() || attributeName == SVGNames::MarkerHeightAttr())
      {
        UpdateSVGRendererForElementChange();
      }
      else
      {
        InvalidateMarkerResource();
      }
      return;
    }

    if (SVGFitToViewBox::IsKnownAttribute(attributeName))
    {
      UpdateSVGRendererForElementChange();
      return;
    }

    SVGElement::SVGAttributeChanged(attributeName);
  }

  void SVGMarkerElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();

    if (!IsFinishedParsingChildren())
    {
      return;
    }

    InvalidateMarkerResource();
  }

  DOMStringAtom SVGMarkerElement::Orient() const noexcept
  {
    auto orient = GetAttribute(SVGNames::OrientAttr().LocalName());
    return orient ? DOMStringAtom(*orient) : null;
  }

  void SVGMarkerElement::SetOrient(const DOMStringAtom &orient) noexcept
  {
    (void)SetAttribute(SVGNames::OrientAttr().LocalName(), orient.ToString());
  }

  void SVGMarkerElement::SetOrientToAuto() noexcept
  {
    (void)_orientType->SetBaseVal(SVGMarkerOrientAuto);
    InvalidateMarkerResource();
  }

  void SVGMarkerElement::SetOrientToAngle(const SVGAngle &angle) noexcept
  {
    _orientAngle->BaseVal()->SetValue(angle.Value());
    _orientAngle->BaseVal()->CommitChange();
    InvalidateMarkerResource();
  }

  void SVGMarkerElement::SetOrientToAutoStartReverse() noexcept
  {
    (void)_orientType->SetBaseVal(SVGMarkerOrientAutoStartReverse);
    InvalidateMarkerResource();
  }

  RenderPtr<RenderElement> SVGMarkerElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceMarker>(*this, krys::move(style));
  }

  bool SVGMarkerElement::SelfHasRelativeLengths() const noexcept
  {
    return RefX().IsRelative() || RefY().IsRelative() || MarkerWidth().IsRelative()
           || MarkerHeight().IsRelative();
  }
}
