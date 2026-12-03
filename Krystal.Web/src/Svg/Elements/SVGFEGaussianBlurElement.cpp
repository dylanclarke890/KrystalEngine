/*
 * Copyright (C) 2004, 2005, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006 Rob Buis <buis@kde.org>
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

#include "Krystal.Web/Svg/Elements/SVGFEGaussianBlurElement.hpp"
#include "Krystal.Web/Graphics/Filters/FEGaussianBlur.hpp"
#include "Krystal.Web/Svg/Graphics/Filters/SVGFilterRenderer.hpp"
#include "Krystal.Web/Svg/Internals/SVGParserUtilities.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/Svg/SVGNames.hpp"

namespace krys::web
{
  SVGFEGaussianBlurElement::SVGFEGaussianBlurElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             SVGElementInterface::FEGaussianBlur),
        _in1(SVGAnimatedString::Create(this)), _stdDeviationX(SVGAnimatedNumber::Create(this)),
        _stdDeviationY(SVGAnimatedNumber::Create(this)),
        _edgeMode(SVGAnimatedEnumeration::Create(this, EdgeModeType::None))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGFEGaussianBlurElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEGaussianBlurElement::_stdDeviationX,
                                         &SVGFEGaussianBlurElement::_stdDeviationY>(
        SVGNames::StdDeviationAttr());
      PropertyRegistry::RegisterProperty<EdgeModeType, &SVGFEGaussianBlurElement::_edgeMode>(
        SVGNames::EdgeModeAttr());
    }
  }

  void SVGFEGaussianBlurElement::SetStdDeviation(float x, float y) noexcept
  {
    _stdDeviationX->SetBaseValInternal(x);
    _stdDeviationY->SetBaseValInternal(y);
    UpdateSVGRendererForElementChange();
  }

  void SVGFEGaussianBlurElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                  Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});

    if (name == SVGNames::StdDeviationAttr())
    {
      if (auto result = svg::ParseNumberOptionalNumber(string))
      {
        _stdDeviationX->SetBaseValInternal(result->first);
        _stdDeviationY->SetBaseValInternal(result->second);
      }
    }
    else if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(string));
    }
    else if (name == SVGNames::EdgeModeAttr())
    {
      auto propertyValue = SVGPropertyTraits<EdgeModeType>::FromString(*this, string);
      if (propertyValue != EdgeModeType::Unknown)
      {
        _edgeMode->SetBaseValInternal<EdgeModeType>(propertyValue);
      }
    }

    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEGaussianBlurElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }

    if (attributeName == SVGNames::StdDeviationAttr() && (StdDeviationX() < 0 || StdDeviationY() < 0))
    {
      InstanceInvalidationGuard guard(*this);
      MarkFilterEffectForRebuild();
      return;
    }

    if (attributeName == SVGNames::StdDeviationAttr() || attributeName == SVGNames::EdgeModeAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }

    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  bool SVGFEGaussianBlurElement::SetFilterEffectAttribute(FilterEffect &effect,
                                                          const QualifiedName &attributeName) noexcept
  {
    auto &feGaussianBlur = Downcast<FEGaussianBlur>(effect);

    if (attributeName == SVGNames::StdDeviationAttr())
    {
      bool stdDeviationXChanged = feGaussianBlur.SetStdDeviationX(StdDeviationX());
      bool stdDeviationYChanged = feGaussianBlur.SetStdDeviationY(StdDeviationY());
      return stdDeviationXChanged || stdDeviationYChanged;
    }

    if (attributeName == SVGNames::EdgeModeAttr())
    {
      return feGaussianBlur.SetEdgeMode(EdgeMode());
    }

    krys_debug_assert_msg(false, "Not reached");
    return false;
  }

  bool SVGFEGaussianBlurElement::IsIdentity() const noexcept
  {
    return !StdDeviationX() && !StdDeviationY();
  }

  IntOutsets SVGFEGaussianBlurElement::Outsets(const RectF &targetBoundingBox,
                                               SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept
  {
    auto stdDeviation = SVGFilterRenderer::CalculateResolvedSize({StdDeviationX(), StdDeviationY()},
                                                                 targetBoundingBox, primitiveUnits);
    return FEGaussianBlur::CalculateOutsets(stdDeviation);
  }

  RefPtr<FilterEffect> SVGFEGaussianBlurElement::CreateFilterEffect(const FilterEffectVector &,
                                                                    const GraphicsContext &) const noexcept
  {
    if (StdDeviationX() < 0 || StdDeviationY() < 0)
    {
      return nullptr;
    }

    return FEGaussianBlur::Create(StdDeviationX(), StdDeviationY(), EdgeMode());
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEGaussianBlurElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    if (StdDeviationX() < 0 || StdDeviationY() < 0)
    {
      return null;
    }
    return FilterPrimitive::GaussianBlur {{StdDeviationX(), StdDeviationY()}, EdgeMode()};
  }
}
