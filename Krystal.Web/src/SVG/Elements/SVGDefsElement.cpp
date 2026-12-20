#include "Krystal.Web/SVG/Elements/SVGDefsElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGHiddenContainer.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGDefsElement::SVGDefsElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Defs)
  {
  }

  RenderPtr<RenderElement> SVGDefsElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    // Its content is laid out for the elements that refer to it, and never painted.
    return CreateRenderer<LegacyRenderSVGHiddenContainer>(RenderObject::Type::LegacySVGHiddenContainer, *this,
                                                          krys::move(style));
  }
}
