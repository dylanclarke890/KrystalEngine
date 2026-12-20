#include "Krystal.Web/SVG/Elements/SVGTextPositioningElement.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInline.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGText.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGTextPositioningElement::SVGTextPositioningElement(Document &document,
                                                       UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                                                       svg::ElementInterface interface) noexcept
      : SVGTextContentElement(document, krys::move(propertyRegistry), interface,
                              svg::ElementFlag::IsSvgTextPositioningElement),
        _x(SVGAnimatedLengthList::Create(this, svg::LengthDirection::Horizontal)),
        _y(SVGAnimatedLengthList::Create(this, svg::LengthDirection::Vertical)),
        _dx(SVGAnimatedLengthList::Create(this, svg::LengthDirection::Horizontal)),
        _dy(SVGAnimatedLengthList::Create(this, svg::LengthDirection::Vertical)),
        _rotate(SVGAnimatedNumberList::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGTextPositioningElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGTextPositioningElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGTextPositioningElement::_dx>(SVGNames::DxAttr());
      PropertyRegistry::RegisterProperty<&SVGTextPositioningElement::_dy>(SVGNames::DyAttr());
      PropertyRegistry::RegisterProperty<&SVGTextPositioningElement::_rotate>(SVGNames::RotateAttr());
    }
  }

  RefPtr<SVGTextPositioningElement>
    SVGTextPositioningElement::ElementFromRenderer(RenderBoxModelObject &renderer) noexcept
  {
    if (!Is<RenderSVGText>(renderer) && !Is<RenderSVGInline>(renderer))
    {
      return nullptr;
    }
    return ShareRefPtr(
      DynamicDowncast<SVGTextPositioningElement>(Downcast<SVGElement>(renderer.GetElement())));
  }

  void SVGTextPositioningElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                   Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::XAttr())
    {
      _x->BaseVal()->Parse(string);
    }
    else if (name == SVGNames::YAttr())
    {
      _y->BaseVal()->Parse(string);
    }
    else if (name == SVGNames::DxAttr())
    {
      _dx->BaseVal()->Parse(string);
    }
    else if (name == SVGNames::DyAttr())
    {
      _dy->BaseVal()->Parse(string);
    }
    else if (name == SVGNames::RotateAttr())
    {
      _rotate->BaseVal()->Parse(string);
    }
    SVGTextContentElement::AttributeChanged(name, oldValue, value);
  }

  void SVGTextPositioningElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      if (attributeName != SVGNames::RotateAttr())
      {
        UpdateRelativeLengthsInformation();
      }
      // The <text> works the characters' positions out from all of its descendants' lists.
      if (auto *renderer = Renderer())
      {
        if (auto *text = RenderSVGText::LocateRenderSVGTextAncestor(*renderer))
        {
          text->SetNeedsPositioningValuesUpdate();
        }
      }
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGTextContentElement::SVGAttributeChanged(attributeName);
  }
}
