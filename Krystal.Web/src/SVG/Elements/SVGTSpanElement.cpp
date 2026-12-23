#include "Krystal.Web/SVG/Elements/SVGTSpanElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGTSpan.hpp"
#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextPathElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGTSpanElement::SVGTSpanElement(Document &document) noexcept
      : SVGTextPositioningElement(document, CreateUnique<PropertyRegistry>(*this),
                                  svg::ElementInterface::TSpan)
  {
  }

  bool SVGTSpanElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    // Only rendered as part of a <text>.
    auto *parent = DynamicDowncast<SVGElement>(ParentNode());
    if (!parent
        || !(Is<SVGAElement>(*parent) || Is<SVGTextElement>(*parent) || Is<SVGTextPathElement>(*parent)
             || Is<SVGTSpanElement>(*parent)))
    {
      return false;
    }
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): SVG's checks for graphics don't apply to text.
    return StyledElement::RendererIsNeeded(style);
  }

  RenderPtr<RenderElement> SVGTSpanElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<RenderSVGTSpan>(*this, krys::move(style));
  }

  bool SVGTSpanElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    if (Is<Text>(child))
    {
      return true;
    }
    auto *element = DynamicDowncast<SVGElement>(child);
    return element && element->IsValid() && (Is<SVGAElement>(*element) || Is<SVGTSpanElement>(*element));
  }
}
