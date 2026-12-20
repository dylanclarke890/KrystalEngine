#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGForeignObject.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGForeignObjectElement::SVGForeignObjectElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this),
                           svg::ElementInterface::ForeignObject),
        _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGForeignObjectElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGForeignObjectElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGForeignObjectElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGForeignObjectElement::_height>(SVGNames::HeightAttr());
    }
  }

  void SVGForeignObjectElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                 Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::WidthAttr())
    {
      _width->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string, svg::NegativeLengths::Forbid));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Vertical, string, svg::NegativeLengths::Forbid));
    }
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGForeignObjectElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    // The rectangle is in the style (they're presentation attributes) and the renderer lays out to it.
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      SetPresentationalHintStyleIsDirty();
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }

  bool SVGForeignObjectElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    // Not inside an element whose content is never painted (<defs>, <symbol>, a resource); <use> doesn't
    // instance a foreign object, so the parent elements are enough.
    for (auto *ancestor = ParentElement(); ancestor && Is<SVGElement>(*ancestor);
         ancestor = ancestor->ParentElement())
    {
      if (ancestor->Renderer() && ancestor->Renderer()->IsLegacyRenderSVGHiddenContainer())
      {
        return false;
      }
    }
    return ParentElement() && SVGGraphicsElement::RendererIsNeeded(style);
  }

  bool SVGForeignObjectElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    // Of SVG content, only an <svg> (a new SVG document fragment) is rendered; other content is rendered as
    // it would be outside SVG.
    if (auto *svgChild = DynamicDowncast<SVGElement>(child))
    {
      return Is<SVGSvgElement>(*svgChild);
    }
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): SVG's restriction to SVG children doesn't apply here.
    return StyledElement::ChildShouldCreateRenderer(child);
  }

  RenderPtr<RenderElement> SVGForeignObjectElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    // Nothing inside a foreign object is composited (see DIFFERENCES.md), so the document isn't told it may
    // have them.
    return CreateRenderer<LegacyRenderSVGForeignObject>(*this, krys::move(style));
  }
}
