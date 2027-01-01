#include "Krystal.Web/SVG/Elements/SVGTextElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGText.hpp"
#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTSpanElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGTextElement::SVGTextElement(Document &document) noexcept
      : SVGTextPositioningElement(document, CreateUnique<PropertyRegistry>(*this),
                                  svg::ElementInterface::Text)
  {
  }

  RenderPtr<RenderElement> SVGTextElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<RenderSVGText>(*this, krys::move(style));
  }

  bool SVGTextElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    // Text, and the elements that can render text inside it.
    if (Is<Text>(child))
    {
      return true;
    }
    auto *element = DynamicDowncast<SVGElement>(child);
    return element && element->IsValid()
           && (Is<SVGAElement>(*element) || Is<SVGTextPathElement>(*element)
               || Is<SVGTSpanElement>(*element));
  }
}
