/*
 * Copyright (C) 2005 Oliver Hunt <ojh16@student.canterbury.ac.nz>
 * Copyright (C) 2018-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Svg/Elements/SVGFEDiffuseLightingElement.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Svg/Elements/SVGFELightElement.hpp"
#include "Krystal.Web/Svg/Internals/SVGParserUtilities.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/Svg/SVGNames.hpp"

namespace krys::web
{
  SVGFEDiffuseLightingElement::SVGFEDiffuseLightingElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             SVGElementInterface::FEDiffuseLighting),
        _in1(SVGAnimatedString::Create(this)), _diffuseConstant(SVGAnimatedNumber::Create(this, 1)),
        _surfaceScale(SVGAnimatedNumber::Create(this, 1)),
        _kernelUnitLengthX(SVGAnimatedNumber::Create(this)),
        _kernelUnitLengthY(SVGAnimatedNumber::Create(this))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_diffuseConstant>(
        SVGNames::DiffuseConstantAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_surfaceScale>(
        SVGNames::SurfaceScaleAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_kernelUnitLengthX,
                                         &SVGFEDiffuseLightingElement::_kernelUnitLengthY>(
        SVGNames::KernelUnitLengthAttr());
    }
  }

  void SVGFEDiffuseLightingElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                     Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});

    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(string));
    }
    else if (name == SVGNames::SurfaceScaleAttr())
    {
      _surfaceScale->SetBaseValInternal(svg::ToFloatOrZero(string));
    }
    else if (name == SVGNames::DiffuseConstantAttr())
    {
      _diffuseConstant->SetBaseValInternal(svg::ToFloatOrZero(string));
    }
    else if (name == SVGNames::KernelUnitLengthAttr())
    {
      if (auto result = svg::ParseNumberOptionalNumber(string))
      {
        _kernelUnitLengthX->SetBaseValInternal(result->first);
        _kernelUnitLengthY->SetBaseValInternal(result->second);
      }
    }

    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEDiffuseLightingElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }

    if (attributeName == SVGNames::DiffuseConstantAttr() || attributeName == SVGNames::SurfaceScaleAttr()
        || attributeName == SVGNames::KernelUnitLengthAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }

    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  void SVGFEDiffuseLightingElement::LightElementAttributeChanged(const SVGFELightElement *lightElement,
                                                                 const QualifiedName &attributeName) noexcept
  {
    if (SVGFELightElement::FindLightElement(this) != lightElement)
    {
      return;
    }

    // The light element has different attribute names.
    PrimitiveAttributeChanged(attributeName);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEDiffuseLightingElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    auto *lightElement = SVGFELightElement::FindLightElement(this);
    auto *renderer = Renderer();
    if (!lightElement || !renderer)
    {
      return null;
    }
    const auto &style = renderer->Style();
    return FilterPrimitive::Lighting {.Specular = false,
                                      .LightingColour =
                                        style.ColorResolvingCurrentColor(style.LightingColor()),
                                      .SurfaceScale = SurfaceScale(),
                                      .DiffuseConstant = DiffuseConstant(),
                                      .KernelUnitLength = {KernelUnitLengthX(), KernelUnitLengthY()},
                                      .Light = lightElement->Light()};
  }
}
