/*
 * Copyright (C) 2004, 2005, 2006, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2006 Samuel Weinig <sam.weinig@gmail.com>
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2014 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2018-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilter.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFilterElement::SVGFilterElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Filter),
        SVGURIReference(this),
        _filterUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)),
        _primitiveUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)),
        _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"-10%")),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"-10%")),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"120%")),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"120%"))
  {
    // Spec: If the x/y attribute is not specified, the effect is as if a value of "-10%" were specified.
    // Spec: If the width/height attribute is not specified, the effect is as if a value of "120%" were
    // specified.
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGFilterElement::_filterUnits>(
        SVGNames::FilterUnitsAttr());
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGFilterElement::_primitiveUnits>(
        SVGNames::PrimitiveUnitsAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_height>(SVGNames::HeightAttr());
    }
  }

  void SVGFilterElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                          Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});

    if (name == SVGNames::FilterUnitsAttr())
    {
      auto propertyValue = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, string);
      if (propertyValue > 0)
      {
        _filterUnits->SetBaseValInternal<SVGUnitTypes::SVGUnitType>(propertyValue);
      }
    }
    else if (name == SVGNames::PrimitiveUnitsAttr())
    {
      auto propertyValue = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, string);
      if (propertyValue > 0)
      {
        _primitiveUnits->SetBaseValInternal<SVGUnitTypes::SVGUnitType>(propertyValue);
      }
    }
    else if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                        svg::NegativeLengths::Allow, u8"-10%"));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                        svg::NegativeLengths::Allow, u8"-10%"));
    }
    else if (name == SVGNames::WidthAttr())
    {
      _width->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                            svg::NegativeLengths::Allow, u8"120%"));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                             svg::NegativeLengths::Allow, u8"120%"));
    }

    SVGURIReference::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGFilterElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsAnimatedLengthAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      SetPresentationalHintStyleIsDirty();
      return;
    }

    if (PropertyRegistry::IsKnownAttribute(attributeName) || SVGURIReference::IsKnownAttribute(attributeName))
    {
      UpdateSVGRendererForElementChange();
      return;
    }

    SVGElement::SVGAttributeChanged(attributeName);
  }

  void SVGFilterElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();

    if (!IsFinishedParsingChildren())
    {
      return;
    }

    UpdateSVGRendererForElementChange();
  }

  RenderPtr<RenderElement> SVGFilterElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceFilter>(*this, krys::move(style));
  }

  bool SVGFilterElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    auto *childElement = DynamicDowncast<SVGElement>(child);
    if (!childElement)
    {
      return false;
    }

    switch (childElement->Interface())
    {
      case svg::ElementInterface::FEBlend:
      case svg::ElementInterface::FEColorMatrix:
      case svg::ElementInterface::FEComponentTransfer:
      case svg::ElementInterface::FEComposite:
      case svg::ElementInterface::FEConvolveMatrix:
      case svg::ElementInterface::FEDiffuseLighting:
      case svg::ElementInterface::FEDisplacementMap:
      case svg::ElementInterface::FEDistantLight:
      case svg::ElementInterface::FEDropShadow:
      case svg::ElementInterface::FEFlood:
      case svg::ElementInterface::FEFuncA:
      case svg::ElementInterface::FEFuncB:
      case svg::ElementInterface::FEFuncG:
      case svg::ElementInterface::FEFuncR:
      case svg::ElementInterface::FEGaussianBlur:
      case svg::ElementInterface::FEImage:
      case svg::ElementInterface::FEMerge:
      case svg::ElementInterface::FEMergeNode:
      case svg::ElementInterface::FEMorphology:
      case svg::ElementInterface::FEOffset:
      case svg::ElementInterface::FEPointLight:
      case svg::ElementInterface::FESpecularLighting:
      case svg::ElementInterface::FESpotLight:
      case svg::ElementInterface::FETile:
      case svg::ElementInterface::FETurbulence:        return true;
      default:                                         break;
    }

    return false;
  }
}
