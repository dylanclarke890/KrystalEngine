#include "Krystal.Web/SVG/Elements/SVGGradientElement.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/SVG/Elements/SVGStopElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"
#include <algorithm>

namespace krys::web
{
  SVGGradientElement::SVGGradientElement(Document &document,
                                         UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                                         svg::ElementInterface interface) noexcept
      : SVGElement(document, krys::move(propertyRegistry), interface), SVGURIReference(this),
        _gradientUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)),
        _gradientTransform(SVGAnimatedTransformList::Create(this)),
        _spreadMethod(SVGAnimatedEnumeration::Create(this, svg::SpreadMethod::Pad))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGGradientElement::_gradientUnits>(
        SVGNames::GradientUnitsAttr());
      PropertyRegistry::RegisterProperty<&SVGGradientElement::_gradientTransform>(
        SVGNames::GradientTransformAttr());
      PropertyRegistry::RegisterProperty<svg::SpreadMethod, &SVGGradientElement::_spreadMethod>(
        SVGNames::SpreadMethodAttr());
    }
  }

  List<GradientStop> SVGGradientElement::BuildStops() noexcept
  {
    List<GradientStop> stops;
    float previousOffset = 0;
    for (auto *child = FirstChild(); child; child = child->NextSibling())
    {
      auto *svgChild = DynamicDowncast<SVGElement>(*child);
      auto *stop = svgChild ? DynamicDowncast<SVGStopElement>(*svgChild) : nullptr;
      if (!stop)
      {
        continue;
      }
      // An offset outside [0, 1] is clamped to it, and one less than a previous stop's is raised to it.
      previousOffset = std::clamp(stop->Offset(), previousOffset, 1.0f);
      stops.push_back(ToGradientStop(previousOffset, stop->StopColorIncludingOpacity()));
    }
    return stops;
  }

  Maybe<List<Ref<SVGGradientElement>>> SVGGradientElement::TemplateChain() noexcept
  {
    List<Ref<SVGGradientElement>> chain;
    HashSet<const SVGGradientElement *> seen;
    RefPtr<SVGGradientElement> current = ShareRefPtr(this);
    while (current && seen.insert(current.get()).second)
    {
      if (!current->Renderer())
      {
        return null;
      }
      chain.push_back(ShareRef(*current));
      auto target = svg::TargetElement(current->Href(), TreeScopeForSVGReferences());
      auto *targetElement = DynamicDowncast<SVGElement>(target.Element.get());
      current = ShareRefPtr(targetElement ? DynamicDowncast<SVGGradientElement>(*targetElement) : nullptr);
    }
    return chain;
  }

  void SVGGradientElement::CollectCommonAttributes(svg::GradientAttributes &attributes) noexcept
  {
    if (!attributes.HasSpreadMethod() && HasAttribute(SVGNames::SpreadMethodAttr().LocalName()))
    {
      attributes.SetSpreadMethod(SpreadMethod());
    }
    if (!attributes.HasGradientUnits() && HasAttribute(SVGNames::GradientUnitsAttr().LocalName()))
    {
      attributes.SetGradientUnits(GradientUnits());
    }
    if (!attributes.HasGradientTransform() && HasAttribute(SVGNames::GradientTransformAttr().LocalName()))
    {
      attributes.SetGradientTransform(GradientTransform().Concatenate());
    }
    // The stops come from the nearest gradient that has some, as in Chrome (see DIFFERENCES.md).
    if (!attributes.HasStops())
    {
      attributes.SetStops(BuildStops());
    }
  }

  void SVGGradientElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::GradientUnitsAttr())
    {
      // An absent or invalid value is the initial value, objectBoundingBox.
      auto units = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, string);
      _gradientUnits->SetBaseValInternal(
        units == SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN ? SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX : units);
    }
    else if (name == SVGNames::GradientTransformAttr())
    {
      _gradientTransform->BaseVal()->Parse(string);
    }
    else if (name == SVGNames::SpreadMethodAttr())
    {
      // An absent or invalid value is the initial value, pad.
      auto spreadMethod = svg::PropertyTraits<svg::SpreadMethod>::FromString(*this, string);
      _spreadMethod->SetBaseValInternal(spreadMethod == svg::SpreadMethod::Unknown ? svg::SpreadMethod::Pad
                                                                                   : spreadMethod);
    }
    SVGURIReference::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGGradientElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName) || SVGURIReference::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }

  void SVGGradientElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    // The stops are built once the parser has added them all.
    if (IsFinishedParsingChildren())
    {
      UpdateSVGRendererForElementChange();
    }
  }
}
