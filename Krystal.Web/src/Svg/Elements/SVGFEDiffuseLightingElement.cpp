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
#include "Krystal.Web/Graphics/Filters/FEDiffuseLighting.hpp"
#include "Krystal.Web/Graphics/Filters/LightSource.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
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

  bool SVGFEDiffuseLightingElement::SetFilterEffectAttribute(FilterEffect &filterEffect,
                                                             const QualifiedName &attributeName) noexcept
  {
    auto &effect = Downcast<FEDiffuseLighting>(filterEffect);
    auto lightElement = [this]
    {
      return SVGFELightElement::FindLightElement(this);
    };

    if (attributeName == SVGNames::LightingColorAttr())
    {
      const auto &style = Renderer()->Style();
      auto color = style.ColorResolvingCurrentColor(style.LightingColor());
      return effect.SetLightingColor(color);
    }
    if (attributeName == SVGNames::SurfaceScaleAttr())
    {
      return effect.SetSurfaceScale(SurfaceScale());
    }
    if (attributeName == SVGNames::DiffuseConstantAttr())
    {
      return effect.SetDiffuseConstant(DiffuseConstant());
    }
    if (attributeName == SVGNames::AzimuthAttr())
    {
      return effect.GetLightSource().SetAzimuth(lightElement()->Azimuth());
    }
    if (attributeName == SVGNames::ElevationAttr())
    {
      return effect.GetLightSource().SetElevation(lightElement()->Elevation());
    }
    if (attributeName == SVGNames::XAttr())
    {
      return effect.GetLightSource().SetX(lightElement()->X());
    }
    if (attributeName == SVGNames::YAttr())
    {
      return effect.GetLightSource().SetY(lightElement()->Y());
    }
    if (attributeName == SVGNames::ZAttr())
    {
      return effect.GetLightSource().SetZ(lightElement()->Z());
    }
    if (attributeName == SVGNames::PointsAtXAttr())
    {
      return effect.GetLightSource().SetPointsAtX(lightElement()->PointsAtX());
    }
    if (attributeName == SVGNames::PointsAtYAttr())
    {
      return effect.GetLightSource().SetPointsAtY(lightElement()->PointsAtY());
    }
    if (attributeName == SVGNames::PointsAtZAttr())
    {
      return effect.GetLightSource().SetPointsAtZ(lightElement()->PointsAtZ());
    }
    if (attributeName == SVGNames::SpecularExponentAttr())
    {
      return effect.GetLightSource().SetSpecularExponent(lightElement()->SpecularExponent());
    }
    if (attributeName == SVGNames::LimitingConeAngleAttr())
    {
      return effect.GetLightSource().SetLimitingConeAngle(lightElement()->LimitingConeAngle());
    }

    krys_debug_assert_msg(false, "Not reached");
    return false;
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

  RefPtr<FilterEffect> SVGFEDiffuseLightingElement::CreateFilterEffect(const FilterEffectVector &,
                                                                       const GraphicsContext &) const noexcept
  {
    auto *lightElement = SVGFELightElement::FindLightElement(this);
    if (!lightElement)
    {
      return nullptr;
    }

    auto *renderer = Renderer();
    if (!renderer)
    {
      return nullptr;
    }

    auto lightSource = lightElement->GetLightSource();
    const auto &style = renderer->Style();

    Colour color = style.ColorResolvingCurrentColor(style.LightingColor());

    return FEDiffuseLighting::Create(color, SurfaceScale(), DiffuseConstant(), KernelUnitLengthX(),
                                     KernelUnitLengthY(), krys::move(lightSource));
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
                                      .Light = lightElement->Light()};
  }
}
