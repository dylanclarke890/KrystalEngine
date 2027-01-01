#include "Krystal.Web/SVG/Elements/SVGTextPathElement.hpp"
#include "Krystal.Web/DOM/Mixins/DocumentOrShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResource.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGTextPath.hpp"
#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTSpanElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGTextPathElement::SVGTextPathElement(Document &document) noexcept
      : SVGTextContentElement(document, CreateUnique<PropertyRegistry>(*this),
                              svg::ElementInterface::TextPath),
        SVGURIReference(this),
        _startOffset(SVGAnimatedLength::Create(this, svg::LengthDirection::Unspecified)),
        _method(SVGAnimatedEnumeration::Create(this, svg::TextPathMethod::Align)),
        _spacing(SVGAnimatedEnumeration::Create(this, svg::TextPathSpacing::Exact)),
        _side(SVGAnimatedEnumeration::Create(this, svg::TextPathSide::Left))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGTextPathElement::_startOffset>(SVGNames::StartOffsetAttr());
      PropertyRegistry::RegisterProperty<svg::TextPathMethod, &SVGTextPathElement::_method>(
        SVGNames::MethodAttr());
      PropertyRegistry::RegisterProperty<svg::TextPathSpacing, &SVGTextPathElement::_spacing>(
        SVGNames::SpacingAttr());
      PropertyRegistry::RegisterProperty<svg::TextPathSide, &SVGTextPathElement::_side>(SVGNames::SideAttr());
    }
  }

  SVGTextPathElement::~SVGTextPathElement() noexcept
  {
    RemoveElementReference();
  }

  void SVGTextPathElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::StartOffsetAttr())
    {
      _startOffset->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Unspecified, string));
    }
    else if (name == SVGNames::MethodAttr())
    {
      // An absent or invalid value is the initial value, align.
      auto method = svg::PropertyTraits<svg::TextPathMethod>::FromString(*this, string);
      _method->SetBaseValInternal(method == svg::TextPathMethod::Unknown ? svg::TextPathMethod::Align
                                                                         : method);
    }
    else if (name == SVGNames::SpacingAttr())
    {
      // An absent or invalid value is the initial value, exact.
      auto spacing = svg::PropertyTraits<svg::TextPathSpacing>::FromString(*this, string);
      _spacing->SetBaseValInternal(spacing == svg::TextPathSpacing::Unknown ? svg::TextPathSpacing::Exact
                                                                            : spacing);
    }
    else if (name == SVGNames::SideAttr())
    {
      _side->SetBaseValInternal(svg::PropertyTraits<svg::TextPathSide>::FromString(*this, string));
    }
    else if (name == SVGNames::PathAttr())
    {
      // `href` is used rather than path data in error.
      _path.reset();
      if (auto path = svg::PathData {}; value && svg::PathData::Parse(*value, path))
      {
        _path = krys::move(path);
      }
    }
    SVGURIReference::ParseAttribute(name, value);
    SVGTextContentElement::AttributeChanged(name, oldValue, value);
  }

  void SVGTextPathElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName) || attributeName == SVGNames::PathAttr())
    {
      InstanceInvalidationGuard guard(*this);
      if (attributeName == SVGNames::StartOffsetAttr())
      {
        UpdateRelativeLengthsInformation();
      }
      UpdateSVGRendererForElementChange();
      return;
    }
    if (SVGURIReference::IsKnownAttribute(attributeName))
    {
      BuildPendingResource();
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGTextContentElement::SVGAttributeChanged(attributeName);
  }

  void SVGTextPathElement::OnPostConnection() noexcept
  {
    SVGTextContentElement::OnPostConnection();
    BuildPendingResource();
  }

  void SVGTextPathElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    bool disconnected = oldAncestor.IsConnected() && !IsConnected();
    SVGTextContentElement::OnRemove(isSubtreeRoot, oldAncestor);
    if (disconnected)
    {
      RemoveElementReference();
    }
  }

  void SVGTextPathElement::BuildPendingResource() noexcept
  {
    // The text is laid out again when the referenced <path> or basic shape changes, or once an element with
    // its id is added.
    RemoveElementReference();
    if (!IsConnected())
    {
      return;
    }

    auto &treeScope = TreeScopeForSVGReferences();
    auto target = svg::TargetElement(Href(), treeScope);
    if (!target.Element)
    {
      if (!target.Identifier.View().empty() && !treeScope.IsPendingSVGResource(*this, target.Identifier))
      {
        treeScope.AddPendingSVGResource(target.Identifier, *this);
        krys_debug_assert(HasPendingResources());
      }
    }
    else if (auto *geometry = DynamicDowncast<SVGElement>(target.Element.get());
             geometry && Is<SVGGeometryElement>(*geometry))
    {
      geometry->AddReferencingElement(*this);
    }

    if (auto *renderer = Renderer())
    {
      LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidation(*renderer);
    }
    if (BoxStyle())
    {
      MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
  }

  bool SVGTextPathElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    // Only rendered as part of a <text>.
    auto *parent = DynamicDowncast<SVGElement>(ParentNode());
    if (!parent || !(Is<SVGAElement>(*parent) || Is<SVGTextElement>(*parent)))
    {
      return false;
    }
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): SVG's checks for graphics don't apply to text.
    return StyledElement::RendererIsNeeded(style);
  }

  RenderPtr<RenderElement> SVGTextPathElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<RenderSVGTextPath>(*this, krys::move(style));
  }

  bool SVGTextPathElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    if (Is<Text>(child))
    {
      return true;
    }
    auto *element = DynamicDowncast<SVGElement>(child);
    return element && element->IsValid() && (Is<SVGAElement>(*element) || Is<SVGTSpanElement>(*element));
  }
}
