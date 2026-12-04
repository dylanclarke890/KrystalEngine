/*
 * Copyright (C) 2004, 2005, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005 Rob Buis <buis@kde.org>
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

#include "Krystal.Web/Svg/Elements/SVGFEComponentTransferElement.hpp"
#include "Krystal.Web/Svg/Elements/SVGComponentTransferFunctionElement.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/Svg/SVGNames.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool
      IsRelevantTransferFunctionElement(const SVGComponentTransferFunctionElement &child) noexcept
    {
      auto name = child.Interface();

      for (auto laterSibling = child.NextElementSibling(); laterSibling;
           laterSibling = laterSibling->NextElementSibling())
      {
        auto *svgSibling = DynamicDowncast<SVGElement>(*laterSibling);
        if (svgSibling && svgSibling->Interface() == name)
        {
          return false;
        }
      }

      return true;
    }
  }

  SVGFEComponentTransferElement::SVGFEComponentTransferElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             SVGElementInterface::FEComponentTransfer),
        _in1(SVGAnimatedString::Create(this))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGFEComponentTransferElement::_in1>(SVGNames::InAttr());
    }
  }

  void SVGFEComponentTransferElement::AttributeChanged(const QualifiedName &name,
                                                       Maybe<DOMStringView> oldValue,
                                                       Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }

    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEComponentTransferElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }

    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  void SVGFEComponentTransferElement::TransferFunctionAttributeChanged(
    SVGComponentTransferFunctionElement &child, const QualifiedName &attributeName) noexcept
  {
    krys_debug_assert(child.ParentNode() == this);

    if (!IsRelevantTransferFunctionElement(child))
    {
      return;
    }

    PrimitiveAttributeOnChildChanged(child, attributeName);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEComponentTransferElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    FilterPrimitive::ComponentTransfer transfer;
    for (auto *child = FirstChild(); child; child = child->NextSibling())
    {
      if (auto *function = DynamicDowncast<SVGComponentTransferFunctionElement>(*child))
      {
        transfer.Functions[static_cast<size_t>(function->Channel())] = function->TransferFunction();
      }
    }
    return transfer;
  }
}
