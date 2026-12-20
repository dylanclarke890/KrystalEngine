#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGHiddenContainer.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGSymbolElement::SVGSymbolElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Symbol),
        SVGFitToViewBox(this)
  {
  }

  void SVGSymbolElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                          Maybe<DOMStringView> value) noexcept
  {
    SVGFitToViewBox::ParseAttribute(name, value);
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGSymbolElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    // The <use> elements that instance the symbol clone it again, with its new view box.
    if (SVGFitToViewBox::IsKnownAttribute(attributeName))
    {
      InvalidateInstances();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }

  bool SVGSymbolElement::SelfHasRelativeLengths() const noexcept
  {
    return HasAttributeNS(null, SVGNames::ViewBoxAttr().LocalName());
  }

  RenderPtr<RenderElement> SVGSymbolElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    // A symbol is rendered through its instances, never where it is.
    return CreateRenderer<LegacyRenderSVGHiddenContainer>(RenderObject::Type::LegacySVGHiddenContainer, *this,
                                                          krys::move(style));
  }
}
