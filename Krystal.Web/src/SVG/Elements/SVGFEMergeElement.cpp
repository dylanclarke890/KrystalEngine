#include "Krystal.Web/SVG/Elements/SVGFEMergeElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEMergeNodeElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGFEMergeElement::SVGFEMergeElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEMerge)
  {
  }

  void SVGFEMergeElement::OnChildrenChanged() noexcept
  {
    // The inputs are the children's, so a change to them changes the filter's graph.
    SVGFilterPrimitiveStandardAttributes::OnChildrenChanged();
    InstanceInvalidationGuard guard(*this);
    MarkFilterEffectForRebuild();
  }

  List<DOMStringAtom> SVGFEMergeElement::FilterEffectInputsNames() const noexcept
  {
    List<DOMStringAtom> names;
    for (auto *child = FirstChild(); child; child = child->NextSibling())
    {
      if (auto *node = DynamicDowncast<SVGFEMergeNodeElement>(*child))
      {
        names.emplace_back(node->In1());
      }
    }
    return names;
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEMergeElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    return FilterPrimitive::Merge {};
  }
}
