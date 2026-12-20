#include "Krystal.Web/SVG/Elements/SVGFELightElement.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEDiffuseLightingElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFESpecularLightingElement.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  SVGFELightElement::SVGFELightElement(Document &document,
                                       UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                                       svg::ElementInterface interface) noexcept
      : SVGElement(document, krys::move(propertyRegistry), interface)
  {
  }

  SVGFELightElement *SVGFELightElement::FindLightElement(const SVGElement &lightingElement) noexcept
  {
    for (auto *child = lightingElement.FirstChild(); child; child = child->NextSibling())
    {
      if (auto *light = DynamicDowncast<SVGFELightElement>(*child))
      {
        return light;
      }
    }
    return nullptr;
  }

  void SVGFELightElement::LightAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    auto *parent = DynamicDowncast<SVGElement>(ParentElement());
    if (!parent)
    {
      return;
    }
    auto *renderer = parent->Renderer();
    if (!renderer || !renderer->IsLegacyRenderSVGResourceFilterPrimitive())
    {
      return;
    }
    if (auto *diffuse = DynamicDowncast<SVGFEDiffuseLightingElement>(*parent))
    {
      InstanceInvalidationGuard guard(*this);
      diffuse->LightElementAttributeChanged(*this, attributeName);
    }
    else if (auto *specular = DynamicDowncast<SVGFESpecularLightingElement>(*parent))
    {
      InstanceInvalidationGuard guard(*this);
      specular->LightElementAttributeChanged(*this, attributeName);
    }
  }

  void SVGFELightElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    if (_nodeFlags.contains(dom::NodeFlag::IsParsingChildren))
    {
      return;
    }
    SVGFilterPrimitiveStandardAttributes::InvalidateFilterPrimitiveParent(this);
  }
}
