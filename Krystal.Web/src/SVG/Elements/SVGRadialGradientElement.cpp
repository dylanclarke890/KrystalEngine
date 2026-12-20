#include "Krystal.Web/SVG/Elements/SVGRadialGradientElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceRadialGradient.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGRadialGradientElement::SVGRadialGradientElement(Document &document) noexcept
      : SVGGradientElement(document, CreateUnique<PropertyRegistry>(*this),
                           svg::ElementInterface::RadialGradient),
        _cx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"50%")),
        _cy(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"50%")),
        _r(SVGAnimatedLength::Create(this, svg::LengthDirection::Unspecified, u8"50%")),
        _fx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"50%")),
        _fy(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"50%")),
        _fr(SVGAnimatedLength::Create(this, svg::LengthDirection::Unspecified, u8"0%"))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGRadialGradientElement::_cx>(SVGNames::CxAttr());
      PropertyRegistry::RegisterProperty<&SVGRadialGradientElement::_cy>(SVGNames::CyAttr());
      PropertyRegistry::RegisterProperty<&SVGRadialGradientElement::_r>(SVGNames::RAttr());
      PropertyRegistry::RegisterProperty<&SVGRadialGradientElement::_fx>(SVGNames::FxAttr());
      PropertyRegistry::RegisterProperty<&SVGRadialGradientElement::_fy>(SVGNames::FyAttr());
      PropertyRegistry::RegisterProperty<&SVGRadialGradientElement::_fr>(SVGNames::FrAttr());
    }
  }

  bool SVGRadialGradientElement::CollectGradientAttributes(svg::RadialGradientAttributes &attributes) noexcept
  {
    auto chain = TemplateChain();
    if (!chain)
    {
      return false;
    }
    for (auto &gradient : *chain)
    {
      gradient->CollectCommonAttributes(attributes);
      auto *radial = DynamicDowncast<SVGRadialGradientElement>(static_cast<SVGElement &>(*gradient));
      if (!radial)
      {
        continue;
      }
      if (!attributes.HasCx() && radial->HasAttribute(SVGNames::CxAttr().LocalName()))
      {
        attributes.SetCx(radial->Cx());
      }
      if (!attributes.HasCy() && radial->HasAttribute(SVGNames::CyAttr().LocalName()))
      {
        attributes.SetCy(radial->Cy());
      }
      if (!attributes.HasR() && radial->HasAttribute(SVGNames::RAttr().LocalName()))
      {
        attributes.SetR(radial->R());
      }
      if (!attributes.HasFx() && radial->HasAttribute(SVGNames::FxAttr().LocalName()))
      {
        attributes.SetFx(radial->Fx());
      }
      if (!attributes.HasFy() && radial->HasAttribute(SVGNames::FyAttr().LocalName()))
      {
        attributes.SetFy(radial->Fy());
      }
      if (!attributes.HasFr() && radial->HasAttribute(SVGNames::FrAttr().LocalName()))
      {
        attributes.SetFr(radial->Fr());
      }
    }
    return true;
  }

  void SVGRadialGradientElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                  Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::CxAttr())
    {
      _cx->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                         svg::NegativeLengths::Allow, u8"50%"));
    }
    else if (name == SVGNames::CyAttr())
    {
      _cy->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                         svg::NegativeLengths::Allow, u8"50%"));
    }
    else if (name == SVGNames::RAttr())
    {
      _r->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Unspecified, string,
                                                        svg::NegativeLengths::Forbid, u8"50%"));
    }
    else if (name == SVGNames::FxAttr())
    {
      _fx->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                         svg::NegativeLengths::Allow, u8"50%"));
    }
    else if (name == SVGNames::FyAttr())
    {
      _fy->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                         svg::NegativeLengths::Allow, u8"50%"));
    }
    else if (name == SVGNames::FrAttr())
    {
      _fr->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Unspecified, string,
                                                         svg::NegativeLengths::Forbid, u8"0%"));
    }
    SVGGradientElement::AttributeChanged(name, oldValue, value);
  }

  void SVGRadialGradientElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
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
    SVGRadialGradientElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceRadialGradient>(*this, krys::move(style));
  }

  bool SVGRadialGradientElement::SelfHasRelativeLengths() const noexcept
  {
    return Cx().IsRelative() || Cy().IsRelative() || R().IsRelative() || Fx().IsRelative()
           || Fy().IsRelative() || Fr().IsRelative();
  }
}
