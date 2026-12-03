/*
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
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

#include "Krystal.Web/Svg/Elements/SVGFEConvolveMatrixElement.hpp"
#include "Krystal.Core/Strings/StringToIntegerConversion.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Svg/Internals/SVGParserUtilities.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/Svg/SVGNames.hpp"
#include <cmath>

namespace krys::web
{
  SVGFEConvolveMatrixElement::SVGFEConvolveMatrixElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             SVGElementInterface::FEConvolveMatrix),
        _in1(SVGAnimatedString::Create(this)), _orderX(SVGAnimatedInteger::Create(this, InitialOrderValue)),
        _orderY(SVGAnimatedInteger::Create(this, InitialOrderValue)),
        _kernelMatrix(SVGAnimatedNumberList::Create(this)),
        _divisor(SVGAnimatedNumber::Create(this, InitialDivisorValue)),
        _bias(SVGAnimatedNumber::Create(this)), _targetX(SVGAnimatedInteger::Create(this)),
        _targetY(SVGAnimatedInteger::Create(this)),
        _edgeMode(SVGAnimatedEnumeration::Create(this, EdgeModeType::Duplicate)),
        _kernelUnitLengthX(SVGAnimatedNumber::Create(this)),
        _kernelUnitLengthY(SVGAnimatedNumber::Create(this)), _preserveAlpha(SVGAnimatedBoolean::Create(this))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_orderX,
                                         &SVGFEConvolveMatrixElement::_orderY>(SVGNames::OrderAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_kernelMatrix>(
        SVGNames::KernelMatrixAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_divisor>(SVGNames::DivisorAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_bias>(SVGNames::BiasAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_targetX>(SVGNames::TargetXAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_targetY>(SVGNames::TargetYAttr());
      PropertyRegistry::RegisterProperty<EdgeModeType, &SVGFEConvolveMatrixElement::_edgeMode>(
        SVGNames::EdgeModeAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_kernelUnitLengthX,
                                         &SVGFEConvolveMatrixElement::_kernelUnitLengthY>(
        SVGNames::KernelUnitLengthAttr());
      PropertyRegistry::RegisterProperty<&SVGFEConvolveMatrixElement::_preserveAlpha>(
        SVGNames::PreserveAlphaAttr());
    }
  }

  void SVGFEConvolveMatrixElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                    Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});

    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(string));
    }
    else if (name == SVGNames::OrderAttr())
    {
      if (auto result = svg::ParseNumberOptionalNumber(string))
      {
        _orderX->SetBaseValInternal(static_cast<int32>(result->first));
        _orderY->SetBaseValInternal(static_cast<int32>(result->second));
      }
      else
      {
        _orderX->SetBaseValInternal(InitialOrderValue);
        _orderY->SetBaseValInternal(InitialOrderValue);
      }
    }
    else if (name == SVGNames::EdgeModeAttr())
    {
      EdgeModeType propertyValue = SVGPropertyTraits<EdgeModeType>::FromString(*this, string);
      if (propertyValue != EdgeModeType::Unknown)
      {
        _edgeMode->SetBaseValInternal<EdgeModeType>(propertyValue);
      }
    }
    else if (name == SVGNames::KernelMatrixAttr())
    {
      _kernelMatrix->BaseVal()->Parse(string);
    }
    else if (name == SVGNames::DivisorAttr())
    {
      if (auto result = svg::ParseNumberFromString(string))
      {
        _divisor->SetBaseValInternal(*result);
      }
      else
      {
        _divisor->SetBaseValInternal(InitialDivisorValue);
      }
    }
    else if (name == SVGNames::BiasAttr())
    {
      _bias->SetBaseValInternal(svg::ToFloatOrZero(string));
    }
    else if (name == SVGNames::TargetXAttr())
    {
      _targetX->SetBaseValInternal(static_cast<int32>(text::ParseInteger<uint32>(string).value_or(0)));
    }
    else if (name == SVGNames::TargetYAttr())
    {
      _targetY->SetBaseValInternal(static_cast<int32>(text::ParseInteger<uint32>(string).value_or(0)));
    }
    else if (name == SVGNames::KernelUnitLengthAttr())
    {
      if (auto result = svg::ParseNumberOptionalNumber(string))
      {
        _kernelUnitLengthX->SetBaseValInternal(result->first);
        _kernelUnitLengthY->SetBaseValInternal(result->second);
      }
      else
      {
        _kernelUnitLengthX->SetBaseValInternal(InitialKernelUnitLengthValue);
        _kernelUnitLengthY->SetBaseValInternal(InitialKernelUnitLengthValue);
      }
    }
    else if (name == SVGNames::PreserveAlphaAttr())
    {
      if (string == u8"true")
      {
        _preserveAlpha->SetBaseValInternal(true);
      }
      else if (string == u8"false")
      {
        _preserveAlpha->SetBaseValInternal(false);
      }
    }

    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  bool SVGFEConvolveMatrixElement::SetFilterEffectAttribute(FilterEffect &filterEffect,
                                                            const QualifiedName &attributeName) noexcept
  {
    auto &effect = Downcast<FEConvolveMatrix>(filterEffect);
    if (attributeName == SVGNames::EdgeModeAttr())
    {
      return effect.SetEdgeMode(EdgeMode());
    }
    if (attributeName == SVGNames::DivisorAttr())
    {
      return effect.SetDivisor(Divisor());
    }
    if (attributeName == SVGNames::BiasAttr())
    {
      return effect.SetBias(Bias());
    }
    if (attributeName == SVGNames::TargetXAttr() || attributeName == SVGNames::TargetYAttr())
    {
      return effect.SetTargetOffset(PointI(TargetX(), TargetY()));
    }
    if (attributeName == SVGNames::KernelUnitLengthAttr())
    {
      return effect.SetKernelUnitLength(PointF(KernelUnitLengthX(), KernelUnitLengthY()));
    }
    if (attributeName == SVGNames::PreserveAlphaAttr())
    {
      return effect.SetPreserveAlpha(PreserveAlpha());
    }

    krys_debug_assert_msg(false, "Not reached");
    return false;
  }

  void SVGFEConvolveMatrixElement::SetOrder(float x, float y) noexcept
  {
    _orderX->SetBaseValInternal(static_cast<int32>(x));
    _orderY->SetBaseValInternal(static_cast<int32>(y));
    UpdateSVGRendererForElementChange();
  }

  void SVGFEConvolveMatrixElement::SetKernelUnitLength(float x, float y) noexcept
  {
    _kernelUnitLengthX->SetBaseValInternal(x);
    _kernelUnitLengthY->SetBaseValInternal(y);
    UpdateSVGRendererForElementChange();
  }

  bool SVGFEConvolveMatrixElement::IsValidTargetXOffset() const noexcept
  {
    auto orderXValue = OrderX();
    auto targetXValue = HasAttribute(SVGNames::TargetXAttr().LocalName())
                          ? TargetX()
                          : static_cast<int32>(std::floor(static_cast<float>(orderXValue) / 2));
    return targetXValue >= 0 && targetXValue < orderXValue;
  }

  bool SVGFEConvolveMatrixElement::IsValidTargetYOffset() const noexcept
  {
    auto orderYValue = OrderY();
    auto targetYValue = HasAttribute(SVGNames::TargetYAttr().LocalName())
                          ? TargetY()
                          : static_cast<int32>(std::floor(static_cast<float>(orderYValue) / 2));
    return targetYValue >= 0 && targetYValue < orderYValue;
  }

  void SVGFEConvolveMatrixElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if ((attributeName == SVGNames::TargetXAttr() || attributeName == SVGNames::OrderAttr())
        && !IsValidTargetXOffset())
    {
      InstanceInvalidationGuard guard(*this);
      MarkFilterEffectForRebuild();
      return;
    }

    if ((attributeName == SVGNames::TargetYAttr() || attributeName == SVGNames::OrderAttr())
        && !IsValidTargetYOffset())
    {
      InstanceInvalidationGuard guard(*this);
      MarkFilterEffectForRebuild();
      return;
    }

    if (attributeName == SVGNames::InAttr() || attributeName == SVGNames::OrderAttr()
        || attributeName == SVGNames::KernelMatrixAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }

    if (attributeName == SVGNames::EdgeModeAttr() || attributeName == SVGNames::DivisorAttr()
        || attributeName == SVGNames::BiasAttr() || attributeName == SVGNames::TargetXAttr()
        || attributeName == SVGNames::TargetYAttr() || attributeName == SVGNames::KernelUnitLengthAttr()
        || attributeName == SVGNames::PreserveAlphaAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }

    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  RefPtr<FilterEffect> SVGFEConvolveMatrixElement::CreateFilterEffect(const FilterEffectVector &,
                                                                      const GraphicsContext &) const noexcept
  {
    auto filterOrder = [&]()
    {
      return SizeI(OrderX(), OrderY());
    };

    auto filterDivisor = [&](const SVGNumberList &kernelMatrix)
    {
      if (HasAttribute(SVGNames::DivisorAttr().LocalName()))
      {
        return Divisor();
      }

      float filterDivisor = 0;

      // The spec says the default value is the sum of all values in kernelMatrix.
      for (const auto &item : kernelMatrix.Items())
      {
        filterDivisor += item->Value();
      }

      // The spec says if the sum is zero, then the divisor is set to the initial value.
      return filterDivisor ? filterDivisor : InitialDivisorValue;
    };

    auto filterTarget = [&](const SizeI &order)
    {
      // The spec says the default value is: targetX = floor ( orderX / 2 ))
      return PointI(HasAttribute(SVGNames::TargetXAttr().LocalName()) ? TargetX() : order.Width() / 2,
                    HasAttribute(SVGNames::TargetYAttr().LocalName()) ? TargetY() : order.Height() / 2);
    };

    auto filterKernelUnitLength = [&]()
    {
      // Spec says default kernelUnitLength is 1.0.
      if (!HasAttribute(SVGNames::KernelUnitLengthAttr().LocalName()))
      {
        return SizeF(1, 1);
      }
      return SizeF(KernelUnitLengthX(), KernelUnitLengthY());
    };

    // Spec says order must be > 0. Bail if it is not.
    auto order = filterOrder();
    if (order.IsEmpty())
    {
      return nullptr;
    }

    const auto &kernelMatrix = KernelMatrix();

    // The spec says this is a requirement, and should bail out if fails
    if (order.UnclampedArea() != kernelMatrix.Length())
    {
      return nullptr;
    }

    // Spec says the specified divisor cannot be 0.
    auto divisor = filterDivisor(kernelMatrix);
    if (!divisor)
    {
      return nullptr;
    }

    auto target = filterTarget(order);
    if (!RectI({}, order).Contains(target))
    {
      return nullptr;
    }

    // Spec says the specified kernelUnitLength cannot be negative or zero.
    auto kernelUnitLength = filterKernelUnitLength();
    if (kernelUnitLength.IsEmpty())
    {
      return nullptr;
    }

    return FEConvolveMatrix::Create(order, divisor, Bias(), target, EdgeMode(), PointF(kernelUnitLength),
                                    PreserveAlpha(), kernelMatrix);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEConvolveMatrixElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    // The spec's requirements: an order above 0 with a kernel value for each cell, a divisor other than 0,
    // the target in the kernel, and a kernel unit length above 0.
    const SizeI order(OrderX(), OrderY());
    const auto &kernelMatrix = KernelMatrix();
    if (order.IsEmpty() || order.UnclampedArea() != kernelMatrix.Length())
    {
      return null;
    }
    float divisor = Divisor();
    if (!HasAttribute(SVGNames::DivisorAttr().LocalName()))
    {
      // The sum of the kernel's values, or 1 if that's 0.
      divisor = 0;
      for (const auto &item : kernelMatrix.Items())
      {
        divisor += item->Value();
      }
      divisor = divisor ? divisor : InitialDivisorValue;
    }
    if (!divisor)
    {
      return null;
    }
    const PointI target(HasAttribute(SVGNames::TargetXAttr().LocalName()) ? TargetX() : order.Width() / 2,
                        HasAttribute(SVGNames::TargetYAttr().LocalName()) ? TargetY() : order.Height() / 2);
    if (!RectI({}, order).Contains(target))
    {
      return null;
    }
    if (HasAttribute(SVGNames::KernelUnitLengthAttr().LocalName())
        && SizeF(KernelUnitLengthX(), KernelUnitLengthY()).IsEmpty())
    {
      return null;
    }
    return FilterPrimitive::ConvolveMatrix {.Order = order,
                                            .Kernel = kernelMatrix,
                                            .Divisor = divisor,
                                            .Bias = Bias(),
                                            .Target = target,
                                            .EdgeMode = EdgeMode(),
                                            .PreserveAlpha = PreserveAlpha()};
  }
}
