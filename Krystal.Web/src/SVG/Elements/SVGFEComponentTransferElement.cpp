#include "Krystal.Web/SVG/Elements/SVGFEComponentTransferElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGComponentTransferFunctionElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  namespace
  {
    // Whether no later sibling is a function for the same channel, which would be used instead.
    KRYS_NODISCARD bool IsTransferFunctionInUse(const SVGComponentTransferFunctionElement &function) noexcept
    {
      for (auto sibling = function.NextElementSibling(); sibling; sibling = sibling->NextElementSibling())
      {
        auto *svgSibling = DynamicDowncast<SVGElement>(*sibling);
        if (svgSibling && svgSibling->Interface() == function.Interface())
        {
          return false;
        }
      }
      return true;
    }
  }

  SVGFEComponentTransferElement::SVGFEComponentTransferElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEComponentTransfer),
        _in1(SVGAnimatedString::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEComponentTransferElement::_in1>(SVGNames::InAttr());
    }
  }

  void SVGFEComponentTransferElement::TransferFunctionAttributeChanged(
    SVGComponentTransferFunctionElement &child, const QualifiedName &attributeName) noexcept
  {
    krys_debug_assert(child.ParentNode() == this);
    if (IsTransferFunctionInUse(child))
    {
      PrimitiveAttributeOnChildChanged(child, attributeName);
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

  Maybe<FilterPrimitive::Effect>
    SVGFEComponentTransferElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    // Each child function replaces any earlier one for its channel.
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
