#include "Krystal.Web/SVG/Elements/SVGMPathElement.hpp"
#include "Krystal.Web/DOM/Mixins/DocumentOrShadowRoot.hpp"
#include "Krystal.Web/SVG/Elements/SVGAnimateMotionElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGMPathElement::SVGMPathElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::MPath),
        SVGURIReference(this)
  {
  }

  SVGMPathElement::~SVGMPathElement() noexcept
  {
    RemoveElementReference();
  }

  RefPtr<SVGGeometryElement> SVGMPathElement::ShapeElement() noexcept
  {
    auto target = svg::TargetElement(Href(), TreeScopeForSVGReferences());
    auto *svgElement = DynamicDowncast<SVGElement>(target.Element.get());
    return svgElement ? ShareRefPtr(DynamicDowncast<SVGGeometryElement>(*svgElement)) : nullptr;
  }

  void SVGMPathElement::TargetPathChanged() noexcept
  {
    if (RefPtr motion = ShareRefPtr(DynamicDowncast<SVGAnimateMotionElement>(ParentNode())))
    {
      motion->UpdateAnimationPath();
    }
  }

  void SVGMPathElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                         Maybe<DOMStringView> value) noexcept
  {
    SVGURIReference::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGMPathElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (SVGURIReference::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      BuildPendingResource();
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }

  void SVGMPathElement::OnPostConnection() noexcept
  {
    SVGElement::OnPostConnection();
    BuildPendingResource();
  }

  void SVGMPathElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    bool disconnected = oldAncestor.IsConnected() && !IsConnected();
    SVGElement::OnRemove(isSubtreeRoot, oldAncestor);
    if (disconnected)
    {
      RemoveElementReference();
    }
  }

  void SVGMPathElement::BuildPendingResource() noexcept
  {
    RemoveElementReference();
    if (!IsConnected())
    {
      return;
    }

    // Follow the referenced element's changes, or wait for an element to take its id.
    auto target = svg::TargetElement(Href(), TreeScopeForSVGReferences());
    if (auto *element = DynamicDowncast<SVGElement>(target.Element.get()))
    {
      element->AddReferencingElement(*this);
    }
    else if (!target.Element)
    {
      auto &treeScope = TreeScopeForSVGReferences();
      if (treeScope.IsPendingSVGResource(*this, target.Identifier))
      {
        return;
      }
      if (!target.Identifier.View().empty())
      {
        treeScope.AddPendingSVGResource(target.Identifier, *this);
        krys_debug_assert(HasPendingResources());
      }
    }
    TargetPathChanged();
  }
}
