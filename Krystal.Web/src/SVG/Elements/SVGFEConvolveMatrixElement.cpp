#include "Krystal.Web/SVG/Elements/SVGFEConvolveMatrixElement.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEConvolveMatrixElement::SVGFEConvolveMatrixElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEConvolveMatrix),
        _in1(SVGAnimatedString::Create(this)), _orderX(SVGAnimatedInteger::Create(this, 3)),
        _orderY(SVGAnimatedInteger::Create(this, 3)), _kernelMatrix(SVGAnimatedNumberList::Create(this)),
        _divisor(SVGAnimatedNumber::Create(this, 1)), _bias(SVGAnimatedNumber::Create(this)),
        _targetX(SVGAnimatedInteger::Create(this)), _targetY(SVGAnimatedInteger::Create(this)),
        _edgeMode(SVGAnimatedEnumeration::Create(this, EdgeModeType::Duplicate)),
        _kernelUnitLengthX(SVGAnimatedNumber::Create(this)),
        _kernelUnitLengthY(SVGAnimatedNumber::Create(this)), _preserveAlpha(SVGAnimatedBoolean::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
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
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::OrderAttr())
    {
      // Numbers that aren't integers are truncated towards zero.
      auto [x, y] = svg::NumberOptionalNumberFromAttribute(value, 3);
      _orderX->SetBaseValInternal(static_cast<int32>(x));
      _orderY->SetBaseValInternal(static_cast<int32>(y));
    }
    else if (name == SVGNames::KernelMatrixAttr())
    {
      _kernelMatrix->BaseVal()->Parse(value.value_or(DOMStringView {}));
    }
    else if (name == SVGNames::DivisorAttr())
    {
      _divisor->SetBaseValInternal(svg::NumberFromAttribute(value, 1));
    }
    else if (name == SVGNames::BiasAttr())
    {
      _bias->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::TargetXAttr())
    {
      _targetX->SetBaseValInternal(svg::IntegerFromAttribute(value, 0));
    }
    else if (name == SVGNames::TargetYAttr())
    {
      _targetY->SetBaseValInternal(svg::IntegerFromAttribute(value, 0));
    }
    else if (name == SVGNames::EdgeModeAttr())
    {
      _edgeMode->SetBaseValInternal(svg::EnumerationFromAttribute(*this, value, EdgeModeType::Duplicate));
    }
    else if (name == SVGNames::KernelUnitLengthAttr())
    {
      auto [x, y] = svg::NumberOptionalNumberFromAttribute(value, 0);
      _kernelUnitLengthX->SetBaseValInternal(x);
      _kernelUnitLengthY->SetBaseValInternal(y);
    }
    else if (name == SVGNames::PreserveAlphaAttr())
    {
      _preserveAlpha->SetBaseValInternal(value == u8"true");
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEConvolveMatrixElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr() || attributeName == SVGNames::OrderAttr()
        || attributeName == SVGNames::KernelMatrixAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::DivisorAttr() || attributeName == SVGNames::BiasAttr()
        || attributeName == SVGNames::TargetXAttr() || attributeName == SVGNames::TargetYAttr()
        || attributeName == SVGNames::EdgeModeAttr() || attributeName == SVGNames::KernelUnitLengthAttr()
        || attributeName == SVGNames::PreserveAlphaAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  FilterPrimitive::Effect SVGFEConvolveMatrixElement::CreateFilterPrimitive() const noexcept
  {
    // Without a kernel value for each cell of an order above 0, it passes its input through.
    // @see https://drafts.csswg.org/filter-effects-1/#element-attrdef-feconvolvematrix-kernelmatrix
    const SizeI order(OrderX(), OrderY());
    const auto &kernelMatrix = KernelMatrix();
    if (order.IsEmpty() || order.UnclampedArea() != kernelMatrix.Length())
    {
      return FilterPrimitive::Offset {};
    }

    // The divisor is by default, or if it's 0, the sum of the kernel's values, or 1 if that's 0.
    float divisor = HasAttribute(SVGNames::DivisorAttr().LocalName()) ? Divisor() : 0;
    if (!divisor)
    {
      for (const auto &item : kernelMatrix.Items())
      {
        divisor += item->Value();
      }
      divisor = divisor ? divisor : 1;
    }

    // The target is by default, or if it isn't in the kernel, the middle cell (rounded down).
    auto targetIn = [&](const QualifiedName &attribute, int32 value, int32 count)
    {
      return HasAttribute(attribute.LocalName()) && value >= 0 && value < count ? value : count / 2;
    };
    const PointI target(targetIn(SVGNames::TargetXAttr(), TargetX(), order.Width()),
                        targetIn(SVGNames::TargetYAttr(), TargetY(), order.Height()));

    // A kernel unit length that isn't above 0 is the default, one pixel.
    auto kernelUnitLength = SizeF(KernelUnitLengthX(), KernelUnitLengthY());
    if (!HasAttribute(SVGNames::KernelUnitLengthAttr().LocalName()) || kernelUnitLength.Width() <= 0
        || kernelUnitLength.Height() <= 0)
    {
      kernelUnitLength = SizeF(1, 1);
    }

    return FilterPrimitive::ConvolveMatrix {.Order = order,
                                            .Kernel = kernelMatrix,
                                            .Divisor = divisor,
                                            .Bias = Bias(),
                                            .Target = target,
                                            .EdgeMode = EdgeMode(),
                                            .PreserveAlpha = PreserveAlpha(),
                                            .KernelUnitLength = kernelUnitLength};
  }
}
