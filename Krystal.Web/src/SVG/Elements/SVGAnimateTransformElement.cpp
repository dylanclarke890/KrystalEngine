/*
 * Copyright (C) 2004, 2005 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008 Apple Inc. All rights reserved.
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

#include "Krystal.Web/SVG/Elements/SVGAnimateTransformElement.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/Transform.hpp"

namespace krys::web
{
  SVGAnimateTransformElement::SVGAnimateTransformElement(Document &document) noexcept
      : SVGAnimateElementBase(document, svg::ElementInterface::AnimateTransform)
  {
  }

  bool SVGAnimateTransformElement::HasValidAttributeType() const noexcept
  {
    if (!TargetElement())
    {
      return false;
    }

    if (GetAttributeType() == AttributeType::CSS)
    {
      return false;
    }

    return SVGAnimateElementBase::HasValidAttributeType();
  }

  void SVGAnimateTransformElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                    Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::TypeAttr())
    {
      // The type is one of the transform functions other than `matrix`.
      auto string = value.value_or(DOMStringView {});
      auto type = svg::ParseTransformType(string);
      _type =
        type && string.empty() && *type != svg::TransformType::Matrix ? *type : svg::TransformType::Unknown;
    }

    SVGAnimateElementBase::AttributeChanged(name, oldValue, value);
  }

  DOMString SVGAnimateTransformElement::AnimateRangeString(DOMStringView string) const noexcept
  {
    DOMString result {svg::Transform::FunctionPrefix(_type)};
    result += string;
    result += u8')';
    return result;
  }
}
