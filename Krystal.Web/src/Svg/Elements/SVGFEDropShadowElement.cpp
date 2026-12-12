/*
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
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

#include "Krystal.Web/Svg/Elements/SVGFEDropShadowElement.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Svg/Internals/SVGParserUtilities.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/Svg/SVGNames.hpp"

namespace krys::web
{
  SVGFEDropShadowElement::SVGFEDropShadowElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             SVGElementInterface::FEDropShadow),
        _in1(SVGAnimatedString::Create(this)), _dx(SVGAnimatedNumber::Create(this, 2)),
        _dy(SVGAnimatedNumber::Create(this, 2)), _stdDeviationX(SVGAnimatedNumber::Create(this, 2)),
        _stdDeviationY(SVGAnimatedNumber::Create(this, 2))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_dx>(SVGNames::DxAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_dy>(SVGNames::DyAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_stdDeviationX,
                                         &SVGFEDropShadowElement::_stdDeviationY>(
        SVGNames::StdDeviationAttr());
    }
  }

  void SVGFEDropShadowElement::SetStdDeviation(float x, float y) noexcept
  {
    _stdDeviationX->SetBaseValInternal(x);
    _stdDeviationY->SetBaseValInternal(y);
    UpdateSVGRendererForElementChange();
  }

  void SVGFEDropShadowElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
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
    else if (name == SVGNames::DxAttr())
    {
      _dx->SetBaseValInternal(svg::ToFloatOrZero(string));
    }
    else if (name == SVGNames::DyAttr())
    {
      _dy->SetBaseValInternal(svg::ToFloatOrZero(string));
    }

    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEDropShadowElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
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

    if (attributeName == SVGNames::StdDeviationAttr() || attributeName == SVGNames::DxAttr()
        || attributeName == SVGNames::DyAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }

    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  bool SVGFEDropShadowElement::IsIdentity() const noexcept
  {
    return !StdDeviationX() && !StdDeviationY() && !Dx() && !Dy();
  }

  IntOutsets SVGFEDropShadowElement::Outsets(const RectF &targetBoundingBox,
                                             SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept
  {
    auto offset = ResolvedPrimitiveSize({Dx(), Dy()}, targetBoundingBox, primitiveUnits);
    auto stdDeviation =
      ResolvedPrimitiveSize({StdDeviationX(), StdDeviationY()}, targetBoundingBox, primitiveUnits);
    return DropShadowOutsets(offset, stdDeviation);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEDropShadowElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    auto *renderer = Renderer();
    if (!renderer || StdDeviationX() < 0 || StdDeviationY() < 0)
    {
      return null;
    }
    const auto &style = renderer->Style();
    return FilterPrimitive::DropShadow {.StandardDeviation = {StdDeviationX(), StdDeviationY()},
                                        .Offset = {Dx(), Dy()},
                                        .ShadowColour = style.ColorResolvingCurrentColor(style.FloodColor()),
                                        .ShadowOpacity = style.FloodOpacity().Value.Value};
  }
}
