#include "Krystal.Web/Svg/Elements/SVGGElement.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGHiddenContainer.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGTransformableContainer.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGGElement::SVGGElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), SVGElementInterface::G)
  {
  }

  RenderPtr<RenderElement> SVGGElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    // SVG 1.1 testsuite explicitly uses constructs like <g display="none"><linearGradient>
    // We still have to create renderers for the <g> & <linearGradient> element, though the
    // subtree may be hidden - we only want the resource renderers to exist so they can be
    // referenced from somewhere else.
    if (style.Display() == css::computed::Display::None)
    {
      return CreateRenderer<LegacyRenderSVGHiddenContainer>(RenderObject::Type::LegacySVGHiddenContainer,
                                                            *this, krys::move(style));
    }

    return CreateRenderer<LegacyRenderSVGTransformableContainer>(*this, krys::move(style));
  }

  bool SVGGElement::RendererIsNeeded(const css::ComputedStyle &) noexcept
  {
    // Unlike SVGElement::rendererIsNeeded(), we still create renderers, even if
    // display is set to 'none' - which is special to SVG <g> container elements.
    auto *parent = dom::TreeTraversal::ParentOrShadowHostElement(*this);
    return parent && Is<SVGElement>(*parent);
  }
}
