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

#include "Krystal.Web/SVG/Elements/SVGFEColorMatrixElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEColorMatrixElement::SVGFEColorMatrixElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEColorMatrix),
        _in1(SVGAnimatedString::Create(this)),
        _type(SVGAnimatedEnumeration::Create(this, ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX)),
        _values(SVGAnimatedNumberList::Create(this))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGFEColorMatrixElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<ColorMatrixType, &SVGFEColorMatrixElement::_type>(
        SVGNames::TypeAttr());
      PropertyRegistry::RegisterProperty<&SVGFEColorMatrixElement::_values>(SVGNames::ValuesAttr());
    }
  }

  bool SVGFEColorMatrixElement::IsInvalidValuesLength() const noexcept
  {
    auto filterType = GetType();
    auto size = _values->CurrentValue().Length();

    return (filterType == ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX && size != 20)
           || (filterType == ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE && size != 1)
           || (filterType == ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE && size != 1);
  }

  void SVGFEColorMatrixElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                 Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});

    if (name == SVGNames::TypeAttr())
    {
      auto propertyValue = svg::PropertyTraits<ColorMatrixType>::FromString(*this, string);
      if (propertyValue != ColorMatrixType::FECOLORMATRIX_TYPE_UNKNOWN)
      {
        _type->SetBaseValInternal<ColorMatrixType>(propertyValue);
      }
    }
    else if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(string));
    }
    else if (name == SVGNames::ValuesAttr())
    {
      _values->BaseVal()->Parse(string);
    }

    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEColorMatrixElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }

    if (attributeName == SVGNames::TypeAttr() || attributeName == SVGNames::ValuesAttr())
    {
      InstanceInvalidationGuard guard(*this);
      if (IsInvalidValuesLength())
      {
        MarkFilterEffectForRebuild();
      }
      else
      {
        PrimitiveAttributeChanged(attributeName);
      }
      return;
    }

    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEColorMatrixElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    // Without values, the type's identity (SVG 1.1 15.10).
    List<float> values;
    if (!HasAttribute(SVGNames::ValuesAttr().LocalName()))
    {
      switch (GetType())
      {
        case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:
          values = {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0};
          break;
        case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE: values = {0}; break;
        case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:  values = {1}; break;
        default:                                            break;
      }
    }
    else
    {
      if (IsInvalidValuesLength())
      {
        return null;
      }
      values = Values();
    }
    return FilterPrimitive::ColourMatrix {GetType(), krys::move(values)};
  }
}
