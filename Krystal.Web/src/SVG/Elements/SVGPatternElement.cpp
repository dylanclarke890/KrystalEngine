#include "Krystal.Web/SVG/Elements/SVGPatternElement.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourcePattern.hpp"
#include "Krystal.Web/SVG/PatternAttributes.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"

namespace krys::web
{
  SVGPatternElement::SVGPatternElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Pattern),
        SVGFitToViewBox(this), SVGTests(this), SVGURIReference(this),
        _patternUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)),
        _patternContentUnits(
          SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)),
        _patternTransform(SVGAnimatedTransformList::Create(this)),
        _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGPatternElement::_patternUnits>(
        SVGNames::PatternUnitsAttr());
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGPatternElement::_patternContentUnits>(
        SVGNames::PatternContentUnitsAttr());
      PropertyRegistry::RegisterProperty<&SVGPatternElement::_patternTransform>(
        SVGNames::PatternTransformAttr());
      PropertyRegistry::RegisterProperty<&SVGPatternElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGPatternElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGPatternElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGPatternElement::_height>(SVGNames::HeightAttr());
    }
  }

  List<Ref<const SVGPatternElement>> SVGPatternElement::TemplateChain() const noexcept
  {
    List<Ref<const SVGPatternElement>> chain;
    HashSet<const SVGPatternElement *> seen;
    RefPtr<const SVGPatternElement> current = ShareRefPtr(this);
    while (current && current->ExistingComputedStyle() && seen.insert(current.get()).second)
    {
      chain.push_back(ShareRef(*current));
      auto target = svg::TargetElement(current->Href(), TreeScopeForSVGReferences());
      auto *targetElement = DynamicDowncast<SVGElement>(target.Element.get());
      current = ShareRefPtr(targetElement ? DynamicDowncast<SVGPatternElement>(*targetElement) : nullptr);
    }
    return chain;
  }

  bool SVGPatternElement::HasContent() const noexcept
  {
    for (auto *child = FirstChild(); child; child = child->NextSibling())
    {
      if (!Is<Element>(*child))
      {
        continue;
      }
      // Elements in other namespaces are content too.
      auto *svgChild = DynamicDowncast<SVGElement>(*child);
      if (!svgChild)
      {
        return true;
      }
      const auto &localName = svgChild->LocalName();
      if (localName != u8"desc" && localName != u8"title" && localName != u8"metadata")
      {
        return true;
      }
    }
    return false;
  }

  void SVGPatternElement::CollectPatternAttributes(svg::PatternAttributes &attributes) const noexcept
  {
    if (!attributes.HasX() && HasAttribute(SVGNames::XAttr().LocalName()))
    {
      attributes.SetX(X());
    }
    if (!attributes.HasY() && HasAttribute(SVGNames::YAttr().LocalName()))
    {
      attributes.SetY(Y());
    }
    if (!attributes.HasWidth() && HasAttribute(SVGNames::WidthAttr().LocalName()))
    {
      attributes.SetWidth(Width());
    }
    if (!attributes.HasHeight() && HasAttribute(SVGNames::HeightAttr().LocalName()))
    {
      attributes.SetHeight(Height());
    }
    if (!attributes.HasViewBox() && HasAttribute(SVGNames::ViewBoxAttr().LocalName()) && HasValidViewBox())
    {
      attributes.SetViewBox(ViewBox());
    }
    if (!attributes.HasPreserveAspectRatio() && HasAttribute(SVGNames::PreserveAspectRatioAttr().LocalName()))
    {
      attributes.SetPreserveAspectRatio(PreserveAspectRatio());
    }
    if (!attributes.HasPatternUnits() && HasAttribute(SVGNames::PatternUnitsAttr().LocalName()))
    {
      attributes.SetPatternUnits(PatternUnits());
    }
    if (!attributes.HasPatternContentUnits() && HasAttribute(SVGNames::PatternContentUnitsAttr().LocalName()))
    {
      attributes.SetPatternContentUnits(PatternContentUnits());
    }
    if (!attributes.HasPatternTransform() && HasAttribute(SVGNames::PatternTransformAttr().LocalName()))
    {
      attributes.SetPatternTransform(PatternTransform().Concatenate());
    }
    if (!attributes.HasPatternContentElement() && HasContent())
    {
      attributes.SetPatternContentElement(*this);
    }
  }

  AffineTransform SVGPatternElement::LocalCoordinateSpaceTransform(svg::TransformScope) const noexcept
  {
    return PatternTransform().Concatenate();
  }

  void SVGPatternElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                           Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::PatternUnitsAttr())
    {
      // An absent or invalid value is the initial value, objectBoundingBox.
      auto units = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, string);
      _patternUnits->SetBaseValInternal(
        units == SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN ? SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX : units);
    }
    else if (name == SVGNames::PatternContentUnitsAttr())
    {
      // An absent or invalid value is the initial value, userSpaceOnUse.
      auto units = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, string);
      _patternContentUnits->SetBaseValInternal(
        units == SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN ? SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE : units);
    }
    else if (name == SVGNames::PatternTransformAttr())
    {
      _patternTransform->BaseVal()->Parse(string);
    }
    else if (name == SVGNames::XAttr())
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
    SVGURIReference::ParseAttribute(name, value);
    SVGTests::ParseAttribute(name, value);
    SVGFitToViewBox::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGPatternElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName) || SVGFitToViewBox::IsKnownAttribute(attributeName)
        || SVGURIReference::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }

  void SVGPatternElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    if (IsFinishedParsingChildren())
    {
      UpdateSVGRendererForElementChange();
    }
  }

  RenderPtr<RenderElement> SVGPatternElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourcePattern>(*this, krys::move(style));
  }
}
