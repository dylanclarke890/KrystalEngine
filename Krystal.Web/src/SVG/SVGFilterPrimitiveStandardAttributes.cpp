#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilterPrimitive.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFilterPrimitiveStandardAttributes::SVGFilterPrimitiveStandardAttributes(
    Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
    svg::ElementInterface interface) noexcept
      : SVGElement(document, krys::move(propertyRegistry), interface),
        _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"0%")),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"0%")),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"100%")),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"100%")),
        _result(SVGAnimatedString::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFilterPrimitiveStandardAttributes::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterPrimitiveStandardAttributes::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterPrimitiveStandardAttributes::_width>(
        SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterPrimitiveStandardAttributes::_height>(
        SVGNames::HeightAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterPrimitiveStandardAttributes::_result>(
        SVGNames::ResultAttr());
    }
  }

  SVGFilterPrimitiveStandardAttributes::~SVGFilterPrimitiveStandardAttributes() noexcept = default;

  EnumSet<FilterEffectGeometry::Flags>
    SVGFilterPrimitiveStandardAttributes::EffectGeometryFlags() const noexcept
  {
    EnumSet<FilterEffectGeometry::Flags> flags;
    if (HasAttribute(SVGNames::XAttr().LocalName()))
    {
      flags.Add(FilterEffectGeometry::Flags::HasX);
    }
    if (HasAttribute(SVGNames::YAttr().LocalName()))
    {
      flags.Add(FilterEffectGeometry::Flags::HasY);
    }
    if (HasAttribute(SVGNames::WidthAttr().LocalName()))
    {
      flags.Add(FilterEffectGeometry::Flags::HasWidth);
    }
    if (HasAttribute(SVGNames::HeightAttr().LocalName()))
    {
      flags.Add(FilterEffectGeometry::Flags::HasHeight);
    }
    return flags;
  }

  void SVGFilterPrimitiveStandardAttributes::PrimitiveAttributeChanged(const QualifiedName &) noexcept
  {
    MarkFilterEffectForRebuild();
  }

  void SVGFilterPrimitiveStandardAttributes::PrimitiveAttributeOnChildChanged(
    KRYS_MAYBE_UNUSED const Element &child, const QualifiedName &) noexcept
  {
    krys_debug_assert(child.ParentNode() == this);
    MarkFilterEffectForRebuild();
  }

  void SVGFilterPrimitiveStandardAttributes::MarkFilterEffectForRebuild() noexcept
  {
    if (auto *renderer = DynamicDowncast<LegacyRenderSVGResourceFilterPrimitive>(Renderer()))
    {
      renderer->MarkFilterEffectForRebuild();
    }
    if (BoxStyle())
    {
      MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
  }

  void SVGFilterPrimitiveStandardAttributes::InvalidateFilterPrimitiveParent(SVGElement *element) noexcept
  {
    if (!element)
    {
      return;
    }
    auto *parent = DynamicDowncast<SVGElement>(element->ParentNode());
    // Only a primitive has a box in a filter.
    const auto *filter = parent ? DynamicDowncast<SVGElement>(parent->ParentElement()) : nullptr;
    if (filter && Is<SVGFilterElement>(*filter) && parent->BoxStyle())
    {
      parent->UpdateSVGRendererForElementChange();
    }
  }

  void SVGFilterPrimitiveStandardAttributes::AttributeChanged(const QualifiedName &name,
                                                              Maybe<DOMStringView> oldValue,
                                                              Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                        svg::NegativeLengths::Allow, u8"0%"));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                        svg::NegativeLengths::Allow, u8"0%"));
    }
    else if (name == SVGNames::WidthAttr())
    {
      // A zero or negative size disables the primitive rather than being an error.
      _width->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                            svg::NegativeLengths::Allow, u8"100%"));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                             svg::NegativeLengths::Allow, u8"100%"));
    }
    else if (name == SVGNames::ResultAttr())
    {
      _result->SetBaseValInternal(DOMString(string));
    }
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }

  void SVGFilterPrimitiveStandardAttributes::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    if (IsFinishedParsingChildren())
    {
      UpdateSVGRendererForElementChange();
    }
  }

  bool SVGFilterPrimitiveStandardAttributes::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    // Only a <filter>'s primitives are used.
    auto *parent = DynamicDowncast<SVGElement>(ParentNode());
    return parent && Is<SVGFilterElement>(*parent) && SVGElement::RendererIsNeeded(style);
  }

  RenderPtr<RenderElement>
    SVGFilterPrimitiveStandardAttributes::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceFilterPrimitive>(*this, krys::move(style));
  }
}
