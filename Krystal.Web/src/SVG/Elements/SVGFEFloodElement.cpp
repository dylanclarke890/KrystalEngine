#include "Krystal.Web/SVG/Elements/SVGFEFloodElement.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGFEFloodElement::SVGFEFloodElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEFlood)
  {
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEFloodElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    // The colour and opacity are properties, so come from the style.
    auto *renderer = Renderer();
    if (!renderer)
    {
      return null;
    }
    const auto &style = renderer->Style();
    return FilterPrimitive::Flood {style.ColorResolvingCurrentColor(style.FloodColor()),
                                   style.FloodOpacity().Value.Value};
  }
}
