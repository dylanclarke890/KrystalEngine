#include "Krystal.Web/SVG/Elements/SVGLinearGradientElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceLinearGradient.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGLinearGradientElement::SVGLinearGradientElement(Document &document) noexcept
      : SVGGradientElement(document, CreateUnique<PropertyRegistry>(*this),
                           svg::ElementInterface::LinearGradient),
        _x1(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"0%")),
        _y1(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"0%")),
        _x2(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"100%")),
        _y2(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"0%"))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGLinearGradientElement::_x1>(SVGNames::X1Attr());
      PropertyRegistry::RegisterProperty<&SVGLinearGradientElement::_y1>(SVGNames::Y1Attr());
      PropertyRegistry::RegisterProperty<&SVGLinearGradientElement::_x2>(SVGNames::X2Attr());
      PropertyRegistry::RegisterProperty<&SVGLinearGradientElement::_y2>(SVGNames::Y2Attr());
    }
  }

  bool SVGLinearGradientElement::CollectGradientAttributes(svg::LinearGradientAttributes &attributes) noexcept
  {
    auto chain = TemplateChain();
    if (!chain)
    {
      return false;
    }
    for (auto &gradient : *chain)
    {
      gradient->CollectCommonAttributes(attributes);
      auto *linear = DynamicDowncast<SVGLinearGradientElement>(static_cast<SVGElement &>(*gradient));
      if (!linear)
      {
        continue;
      }
      if (!attributes.HasX1() && linear->HasAttribute(SVGNames::X1Attr().LocalName()))
      {
        attributes.SetX1(linear->X1());
      }
      if (!attributes.HasY1() && linear->HasAttribute(SVGNames::Y1Attr().LocalName()))
      {
        attributes.SetY1(linear->Y1());
      }
      if (!attributes.HasX2() && linear->HasAttribute(SVGNames::X2Attr().LocalName()))
      {
        attributes.SetX2(linear->X2());
      }
      if (!attributes.HasY2() && linear->HasAttribute(SVGNames::Y2Attr().LocalName()))
      {
        attributes.SetY2(linear->Y2());
      }
    }
    return true;
  }

  void SVGLinearGradientElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                  Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::X1Attr())
    {
      _x1->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                         svg::NegativeLengths::Allow, u8"0%"));
    }
    else if (name == SVGNames::Y1Attr())
    {
      _y1->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                         svg::NegativeLengths::Allow, u8"0%"));
    }
    else if (name == SVGNames::X2Attr())
    {
      _x2->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                         svg::NegativeLengths::Allow, u8"100%"));
    }
    else if (name == SVGNames::Y2Attr())
    {
      _y2->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                         svg::NegativeLengths::Allow, u8"0%"));
    }
    SVGGradientElement::AttributeChanged(name, oldValue, value);
  }

  void SVGLinearGradientElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateRelativeLengthsInformation();
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGradientElement::SVGAttributeChanged(attributeName);
  }

  RenderPtr<RenderElement>
    SVGLinearGradientElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceLinearGradient>(*this, krys::move(style));
  }

  bool SVGLinearGradientElement::SelfHasRelativeLengths() const noexcept
  {
    return X1().IsRelative() || Y1().IsRelative() || X2().IsRelative() || Y2().IsRelative();
  }
}
