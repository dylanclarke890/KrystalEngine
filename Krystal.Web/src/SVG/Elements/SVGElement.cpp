#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/DOM/Events/Event.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderAncestorIterator.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceContainer.hpp"
#include "Krystal.Web/SVG/DocumentExtensions.hpp"
#include "Krystal.Web/SVG/ElementRareData.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "Krystal.Web/SVG/PresentationAttributes.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedProperty.hpp"
#include "Krystal.Web/SVG/Properties/Property.hpp"
#include "Krystal.Web/SVG/Properties/PropertyAnimatorFactory.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    // An SVG element's parent or shadow host, if it's an SVG element of type T.
    template <typename T>
    KRYS_NODISCARD T *SVGParentOrShadowHostOfType(const Node &node) noexcept
    {
      auto *svgElement = DynamicDowncast<SVGElement>(dom::TreeTraversal::ParentOrShadowHostNode(node));
      return svgElement ? DynamicDowncast<T>(*svgElement) : nullptr;
    }

    template <typename T>
    KRYS_NODISCARD T *SVGElementOfType(Node *node) noexcept
    {
      auto *svgElement = DynamicDowncast<SVGElement>(node);
      return svgElement ? DynamicDowncast<T>(*svgElement) : nullptr;
    }
  }

  SVGElement::SVGElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                         svg::ElementInterface interface, svg::ElementFlags flags,
                         dom::NodeFlags nodeFlags) noexcept
      : StyledElement(
          document, dom::NullQualifiedName(),
          dom::NodeFlags {dom::NodeFlag::IsSVGElement, dom::NodeFlag::HasCustomStyleResolveCallbacks}
            | nodeFlags),
        _svgElementFlags(flags), _interface(interface),
        _propertyAnimatorFactory(CreateUnique<svg::PropertyAnimatorFactory>()),
        _propertyRegistry(krys::move(propertyRegistry)), _className(SVGAnimatedString::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGElement::_className>(SVGNames::ClassAttr());
    }
  }

  SVGElement::SVGElement(Document &document, svg::ElementInterface interface, svg::ElementFlags flags,
                         dom::NodeFlags nodeFlags) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), interface, flags, nodeFlags)
  {
  }

  SVGElement::SVGElement(Document &document) noexcept : SVGElement(document, svg::ElementInterface::None)
  {
  }

  // NOTE: the elements that refer to this one, its instances and its original hold it weakly, as it holds
  // them, so nothing is left pointing at it. A connected element isn't destroyed (its parent keeps it), so
  // they're told it's gone only as it leaves the document (`OnRemove`); a document's teardown destroys its
  // elements in no particular order without removing them.
  SVGElement::~SVGElement() noexcept
  {
    if (HasPendingResources())
    {
      TreeScopeForSVGReferences().RemoveElementFromPendingSVGResources(*this);
      krys_debug_assert(!HasPendingResources());
    }
  }

  svg::ElementRareData &SVGElement::EnsureSVGRareData() noexcept
  {
    if (!_svgRareData)
    {
      _svgRareData = CreateUnique<svg::ElementRareData>();
    }
    return *_svgRareData;
  }

#pragma region SVGElement

  DOMStringAtom SVGElement::ClassName() const noexcept
  {
    return DOMStringAtom {_className->CurrentValue()};
  }

  SVGSvgElement *SVGElement::OwnerSVGElement() const noexcept
  {
    if (IsOutermostSVGSVGElement())
    {
      return nullptr;
    }
    for (auto *node = dom::TreeTraversal::ParentOrShadowHostNode(*this); node;
         node = dom::TreeTraversal::ParentOrShadowHostNode(*node))
    {
      if (auto *svg = SVGElementOfType<SVGSvgElement>(node))
      {
        return svg;
      }
    }
    return nullptr;
  }

  SVGElement *SVGElement::ViewportElement() const noexcept
  {
    if (IsOutermostSVGSVGElement())
    {
      return nullptr;
    }
    for (auto *node = dom::TreeTraversal::ParentOrShadowHostNode(*this); node;
         node = dom::TreeTraversal::ParentOrShadowHostNode(*node))
    {
      auto *element = DynamicDowncast<SVGElement>(node);
      if (!element)
      {
        continue;
      }
      if (Is<SVGSvgElement>(*element)
          || (Is<SVGSymbolElement>(*element) && element->CorrespondingUseElement()))
      {
        return element;
      }
    }
    return nullptr;
  }

#pragma endregion

#pragma region SVGElementInstance

  SVGElement *SVGElement::CorrespondingElement() const noexcept
  {
    return _svgRareData ? _svgRareData->CorrespondingElement() : nullptr;
  }

  SVGUseElement *SVGElement::CorrespondingUseElement() const noexcept
  {
    auto *root = dom::TreeTraversal::ContainingShadowRoot(*this);
    if (!root || root->Mode() != dom::ShadowRootMode::UserAgent)
    {
      return nullptr;
    }
    return SVGElementOfType<SVGUseElement>(root->Host());
  }

#pragma endregion

#pragma region Element kinds

  bool SVGElement::IsInnerSVGSVGElement() const noexcept
  {
    // An <svg> out of a tree counts as outermost.
    return IsSVGSvgElement() && Is<SVGElement>(ParentNode());
  }

  bool SVGElement::IsOutermostSVGSVGElement() const noexcept
  {
    if (!IsSVGSvgElement())
    {
      return false;
    }
    auto *parent = ParentNode();
    if (!parent || SVGElementOfType<SVGForeignObjectElement>(parent))
    {
      return true;
    }
    // An <svg> in a <use> element's shadow tree is drawn inside the <use>'s.
    if (IsInShadowTree() && SVGElementOfType<SVGUseElement>(dom::TreeTraversal::ShadowHost(*this)))
    {
      return false;
    }
    return !Is<SVGElement>(*parent);
  }

#pragma endregion

#pragma region Geometry

  AffineTransform SVGElement::LocalCoordinateSpaceTransform(svg::TransformScope) const noexcept
  {
    return {};
  }

  Maybe<RectF> SVGElement::GetBoundingBox() const noexcept
  {
    if (const auto *placement = painting::PlacementOf(*this))
    {
      const auto *fragment =
        Is<SVGGraphicsElement>(*this) ? painting::SVGFragmentOf(*placement, *this) : nullptr;
      return fragment ? Maybe<RectF>(fragment->ObjectBoundingBox.value_or(RectF {})) : null;
    }
    auto *renderer = Renderer();
    if (!renderer || !Is<SVGGraphicsElement>(*this))
    {
      return null;
    }
    return renderer->ObjectBoundingBox();
  }

  bool SVGElement::HasAssociatedSVGLayoutBox() const noexcept
  {
    if (const auto *placement = painting::PlacementOf(*this))
    {
      const auto *fragment = painting::SVGFragmentOf(*placement, *this);
      return fragment && fragment->Type != layout::SVGFragmentType::Root;
    }
    auto *renderer = Renderer();
    return renderer && !renderer->IsLegacyRenderSVGRoot();
  }

  bool SVGElement::HasRelativeLengths() const noexcept
  {
    return _selfHasRelativeLengths
           || std::ranges::any_of(_childElementsWithRelativeLengths,
                                  [](const WeakPtr<SVGElement> &child) { return !!child; });
  }

  void SVGElement::UpdateRelativeLengthsInformation() noexcept
  {
    _hasInitializedRelativeLengthsState = true;
    _selfHasRelativeLengths = SelfHasRelativeLengths();
    if (auto *parent = DynamicDowncast<SVGElement>(ParentNode()))
    {
      parent->UpdateRelativeLengthsInformationForChild(HasRelativeLengths(), *this);
    }
  }

  void SVGElement::UpdateRelativeLengthsInformationForChild(bool hasRelativeLengths,
                                                            SVGElement &child) noexcept
  {
    krys_assert(child.ParentNode() == this || (!hasRelativeLengths && !child.ParentNode()));
    std::erase_if(_childElementsWithRelativeLengths,
                  [&](const WeakPtr<SVGElement> &entry) { return !entry || entry.get() == &child; });

    // The parent is told only when this element starts or stops having relative lengths.
    bool changed = false;
    if (hasRelativeLengths)
    {
      _childElementsWithRelativeLengths.push_back(CreateWeakPtr(&child));
      changed = !_hasRegisteredWithParentForRelativeLengths;
    }
    else
    {
      changed = _childElementsWithRelativeLengths.empty() && _hasRegisteredWithParentForRelativeLengths;
    }
    if (!changed)
    {
      return;
    }
    if (auto *parent = DynamicDowncast<SVGElement>(ParentNode()))
    {
      _hasRegisteredWithParentForRelativeLengths = hasRelativeLengths;
      parent->UpdateRelativeLengthsInformationForChild(hasRelativeLengths, *this);
    }
  }

#pragma endregion

#pragma region Style

  const css::ComputedStyle *SVGElement::PaintedStyle() const noexcept
  {
    if (const auto *style = BoxStyle())
    {
      return style;
    }
    return const_cast<SVGElement *>(this)->ComputedStyle(null);
  }

  css::computed::ColorInterpolation SVGElement::GetColorInterpolation() const noexcept
  {
    const auto *style = PaintedStyle();
    return style ? style->ColorInterpolationFilters() : css::computed::ColorInterpolation::Auto;
  }

  const css::ComputedStyle *
    SVGElement::ComputedStyle(const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
  {
    if (!_svgRareData || !_svgRareData->UseOverrideComputedStyle())
    {
      return Element::ComputedStyle(pseudoElementIdentifier);
    }
    const css::ComputedStyle *parentStyle = nullptr;
    if (RefPtr parent = ShareRefPtr(dom::TreeTraversal::ParentOrShadowHostElement(*this)))
    {
      parentStyle = parent->BoxStyle();
    }
    return _svgRareData->OverrideComputedStyle(*this, parentStyle);
  }

  void SVGElement::WillRecalcStyle(EnumSet<css::StyleChange> change) noexcept
  {
    if (!_svgRareData || StyleResolutionShouldRecompositeLayer())
    {
      return;
    }
    // A change that isn't the SMIL animations' own changes the base value they animate from.
    if (!change.empty() || NeedsStyleRecalc())
    {
      _svgRareData->InvalidateOverrideComputedStyle();
    }
  }

  Maybe<css::ResolvedStyle>
    SVGElement::ResolveCustomStyle(const css::StyleResolutionContext &resolutionContext,
                                   const css::ComputedStyle *) noexcept
  {
    // An instance takes its original's style, matched in the original's tree.
    if (RefPtr<SVGElement> original = ShareRefPtr(CorrespondingElement()))
    {
      auto originalContext = resolutionContext;
      originalContext.SelectorMatchingState = nullptr;
      originalContext.IsSVGUseTreeRoot = true;
      return original->ResolveStyle(originalContext);
    }
    return ResolveStyle(resolutionContext);
  }

  void SVGElement::SetPresentationalHintStyleIsDirty() noexcept
  {
    InvalidatePresentationalHintStyle();
    InvalidateStyle();
  }

  void SVGElement::UpdateSVGRendererForElementChange() noexcept
  {
    NodeDocument().UpdateSVGRenderer(*this);
  }

  bool SVGElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                      const DOMStringAtom &namespaceURI) const noexcept
  {
    return svg::PresentationAttributeProperty(*this, localName, namespaceURI) != css::PropertyId::Invalid
           || StyledElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void SVGElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                          const DOMStringAtom &namespaceURI,
                                                          DOMStringView value,
                                                          css::MutableStyleProperties &style) noexcept
  {
    auto property = svg::PresentationAttributeProperty(*this, localName, namespaceURI);
    if (property != css::PropertyId::Invalid)
    {
      AddPropertyToPresentationalHintStyle(style, property, CSSOMString(value));
    }
  }

  bool SVGElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    // An SVG element is rendered only inside SVG: one whose parent isn't an SVG element is left out, as SVG
    // leaves out elements from other namespaces.
    // @see https://svgwg.org/svg2-draft/extend.html#PrivateElementsAndAttribute
    auto *parent = dom::TreeTraversal::ParentOrShadowHostElement(*this);
    return (!parent || Is<SVGElement>(*parent)) && StyledElement::RendererIsNeeded(style);
  }

  bool SVGElement::HasSVGParent() const noexcept
  {
    auto *parent = dom::TreeTraversal::ParentOrShadowHostElement(*this);
    return parent && Is<SVGElement>(*parent);
  }

  bool SVGElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    auto *svgChild = DynamicDowncast<SVGElement>(child);
    if (!svgChild)
    {
      return false;
    }
    // Text content children are laid out by their <text> element's renderer.
    auto tagName = svgChild->TagQualifiedName().TagName();
    if (tagName == TagName::textPath || tagName == TagName::tspan)
    {
      return false;
    }
    return svgChild->IsValid();
  }

#pragma endregion

#pragma region Properties

  void SVGElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                      Maybe<DOMStringView> value, const DOMStringAtom &namespaceURI) noexcept
  {
    AttributeChanged(QualifiedName {namespaceURI, null, localName}, oldValue, value);
  }

  void SVGElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                    Maybe<DOMStringView> value) noexcept
  {
    StyledElement::OnAttributeChanged(name.LocalName(), oldValue, value, name.NamespaceURI());

    if (name == SVGNames::IdAttr())
    {
      svg::DocumentExtensions::RebuildReferencesTo(*this);
      // What's drawn with it is found by its id.
      MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
    else if (name == SVGNames::ClassAttr())
    {
      _className->SetBaseValInternal(DOMString {value.value_or(DOMStringView {})});
    }

    // The style attribute is parsed when the style is next resolved; only the instances need to know.
    if (name == SVGNames::StyleAttr())
    {
      InvalidateInstances();
      return;
    }
    SVGAttributeChanged(name);
  }

  void SVGElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (svg::PresentationAttributeProperty(*this, attributeName.LocalName(), attributeName.NamespaceURI())
        != css::PropertyId::Invalid)
    {
      InvalidateInstances();
      return;
    }

    if (attributeName == SVGNames::ClassAttr())
    {
      // The element's classes are read from its class attribute, so a change to className through the DOM is
      // written to the attribute now, whose change steps invalidate the style.
      if (auto value = _propertyRegistry->Synchronize(attributeName))
      {
        (void)SetAttribute(attributeName.LocalName(), krys::move(*value));
      }
      InvalidateInstances();
      return;
    }

    if (attributeName == SVGNames::IdAttr())
    {
      // Resource renderers are found by their element's id.
      if (auto *container = DynamicDowncast<LegacyRenderSVGResourceContainer>(Renderer()))
      {
        container->IdChanged();
      }
      if (IsConnected())
      {
        BuildPendingResourcesIfNeeded();
      }
      InvalidateInstances();
    }
  }

  void SVGElement::CommitPropertyChange(svg::Property *property) noexcept
  {
    // The property is the top-level one the attribute reflects (an SVGLengthList rather than an SVGLength in
    // it), so the attribute is written from it.
    property->SetDirty();
    SetAnimatedSVGAttributesAreDirty();
    SVGAttributeChanged(_propertyRegistry->PropertyAttributeName(*property));
  }

  void SVGElement::CommitPropertyChange(svg::AnimatedProperty &animatedProperty) noexcept
  {
    auto attributeName = _propertyRegistry->AnimatedPropertyAttributeName(animatedProperty);
    krys_assert(attributeName != dom::NullQualifiedName());

    // A property that's also in the style (the rect's x) is written to its attribute now, for the style to
    // see; the others when the attribute is next read.
    if (_propertyRegistry->IsAnimatedStylePropertyAttribute(attributeName))
    {
      SetSynchronizedLazyAttribute(attributeName, animatedProperty.BaseValAsString());
    }
    else
    {
      _propertyRegistry->SetAnimatedPropertyDirty(attributeName, animatedProperty);
    }
    SetAnimatedSVGAttributesAreDirty();
    SVGAttributeChanged(attributeName);
  }

  void SVGElement::SynchronizeSVGAttribute(const QualifiedName &name) noexcept
  {
    if (auto value = _propertyRegistry->Synchronize(name))
    {
      SetSynchronizedLazyAttribute(name, krys::move(*value));
    }
  }

  void SVGElement::SynchronizeAllSVGAttributes() noexcept
  {
    for (auto &[name, value] : _propertyRegistry->SynchronizeAllAttributes())
    {
      SetSynchronizedLazyAttribute(name, krys::move(value));
    }
  }

  void SVGElement::SetAnimatedSVGAttributesAreDirty() noexcept
  {
    _nodeFlags.Add(dom::NodeFlag::AnimatedSVGAttributesAreDirty);
  }

  void SVGElement::DetachAllProperties() noexcept
  {
    _propertyRegistry->DetachAllProperties();
  }

  bool SVGElement::IsAnimatedPropertyAttribute(const QualifiedName &attributeName) const noexcept
  {
    return _propertyRegistry->IsAnimatedPropertyAttribute(attributeName);
  }

  svg::ConditionalProcessingAttributes &SVGElement::ConditionalProcessingAttributes() noexcept
  {
    return EnsureSVGRareData().EnsureConditionalProcessingAttributes(*this);
  }

  svg::ConditionalProcessingAttributes *SVGElement::ConditionalProcessingAttributesIfExists() const noexcept
  {
    return _svgRareData ? _svgRareData->ConditionalProcessingAttributesIfExists() : nullptr;
  }

#pragma endregion

#pragma region SMIL animation

  bool SVGElement::IsAnimatedAttribute(const QualifiedName &attributeName) const noexcept
  {
    return svg::PropertyAnimatorFactory::IsKnownAttribute(attributeName)
           || IsAnimatedPropertyAttribute(attributeName);
  }

  bool SVGElement::IsAnimatedStyleAttribute(const QualifiedName &attributeName) const noexcept
  {
    return svg::PropertyAnimatorFactory::IsKnownAttribute(attributeName)
           || _propertyRegistry->IsAnimatedStylePropertyAttribute(attributeName);
  }

  RefPtr<svg::AttributeAnimator> SVGElement::CreateAnimator(const QualifiedName &attributeName,
                                                            svg::AnimationMode animationMode,
                                                            svg::CalcMode calcMode, bool isAccumulated,
                                                            bool isAdditive) noexcept
  {
    // A presentation attribute ("fill", "fill-opacity") is animated in the style.
    if (auto animator = PropertyAnimatorFactory().CreateAnimator(attributeName, animationMode, calcMode,
                                                                 isAccumulated, isAdditive))
    {
      return animator;
    }

    // Otherwise the property that reflects the attribute is, with the instances' properties following it.
    RefPtr animator =
      _propertyRegistry->CreateAnimator(attributeName, animationMode, calcMode, isAccumulated, isAdditive);
    if (animator)
    {
      for (auto &instance : Instances())
      {
        instance->_propertyRegistry->AppendAnimatedInstance(attributeName, *animator);
      }
    }
    return animator;
  }

  void SVGElement::AnimatorWillBeDeleted(const QualifiedName &attributeName) noexcept
  {
    PropertyAnimatorFactory().AnimatorWillBeDeleted(attributeName);
  }

  QualifiedName SVGElement::AnimatableAttributeForName(DOMStringView localName) noexcept
  {
    static const NeverDestroyed<HashMap<DOMStringView, QualifiedName>> animatableAttributes = []
    {
      const Array names {
        &SVGNames::ClassAttr(),
        &SVGNames::AmplitudeAttr(),
        &SVGNames::AzimuthAttr(),
        &SVGNames::BaseFrequencyAttr(),
        &SVGNames::BiasAttr(),
        &SVGNames::ClipPathUnitsAttr(),
        &SVGNames::CxAttr(),
        &SVGNames::CyAttr(),
        &SVGNames::DiffuseConstantAttr(),
        &SVGNames::DivisorAttr(),
        &SVGNames::DxAttr(),
        &SVGNames::DyAttr(),
        &SVGNames::EdgeModeAttr(),
        &SVGNames::ElevationAttr(),
        &SVGNames::ExponentAttr(),
        &SVGNames::FilterUnitsAttr(),
        &SVGNames::FxAttr(),
        &SVGNames::FyAttr(),
        &SVGNames::GradientTransformAttr(),
        &SVGNames::GradientUnitsAttr(),
        &SVGNames::HeightAttr(),
        &SVGNames::In2Attr(),
        &SVGNames::InAttr(),
        &SVGNames::InterceptAttr(),
        &SVGNames::K1Attr(),
        &SVGNames::K2Attr(),
        &SVGNames::K3Attr(),
        &SVGNames::K4Attr(),
        &SVGNames::KernelMatrixAttr(),
        &SVGNames::KernelUnitLengthAttr(),
        &SVGNames::LengthAdjustAttr(),
        &SVGNames::LimitingConeAngleAttr(),
        &SVGNames::MarkerHeightAttr(),
        &SVGNames::MarkerUnitsAttr(),
        &SVGNames::MarkerWidthAttr(),
        &SVGNames::MaskContentUnitsAttr(),
        &SVGNames::MaskUnitsAttr(),
        &SVGNames::MethodAttr(),
        &SVGNames::ModeAttr(),
        &SVGNames::NumOctavesAttr(),
        &SVGNames::OffsetAttr(),
        &SVGNames::OperatorAttr(),
        &SVGNames::OrderAttr(),
        &SVGNames::OrientAttr(),
        &SVGNames::PathLengthAttr(),
        &SVGNames::PatternContentUnitsAttr(),
        &SVGNames::PatternTransformAttr(),
        &SVGNames::PatternUnitsAttr(),
        &SVGNames::PointsAtXAttr(),
        &SVGNames::PointsAtYAttr(),
        &SVGNames::PointsAtZAttr(),
        &SVGNames::PreserveAlphaAttr(),
        &SVGNames::PreserveAspectRatioAttr(),
        &SVGNames::PrimitiveUnitsAttr(),
        &SVGNames::RadiusAttr(),
        &SVGNames::RAttr(),
        &SVGNames::RefXAttr(),
        &SVGNames::RefYAttr(),
        &SVGNames::ResultAttr(),
        &SVGNames::RotateAttr(),
        &SVGNames::RxAttr(),
        &SVGNames::RyAttr(),
        &SVGNames::ScaleAttr(),
        &SVGNames::SeedAttr(),
        &SVGNames::SlopeAttr(),
        &SVGNames::SpacingAttr(),
        &SVGNames::SpecularConstantAttr(),
        &SVGNames::SpecularExponentAttr(),
        &SVGNames::SpreadMethodAttr(),
        &SVGNames::StartOffsetAttr(),
        &SVGNames::StdDeviationAttr(),
        &SVGNames::StitchTilesAttr(),
        &SVGNames::SurfaceScaleAttr(),
        &SVGNames::TableValuesAttr(),
        &SVGNames::TargetAttr(),
        &SVGNames::TargetXAttr(),
        &SVGNames::TargetYAttr(),
        &SVGNames::TransformAttr(),
        &SVGNames::TypeAttr(),
        &SVGNames::ValuesAttr(),
        &SVGNames::ViewBoxAttr(),
        &SVGNames::WidthAttr(),
        &SVGNames::X1Attr(),
        &SVGNames::X2Attr(),
        &SVGNames::XAttr(),
        &SVGNames::XChannelSelectorAttr(),
        &SVGNames::Y1Attr(),
        &SVGNames::Y2Attr(),
        &SVGNames::YAttr(),
        &SVGNames::YChannelSelectorAttr(),
        &SVGNames::ZAttr(),
        &SVGNames::HrefAttr(),
      };
      HashMap<DOMStringView, QualifiedName> map;
      for (const auto *name : names)
      {
        KRYS_MAYBE_UNUSED auto [iterator, isNewEntry] = map.try_emplace(name->LocalName().View(), *name);
        krys_debug_assert(isNewEntry);
      }
      return map;
    }();
    auto iterator = animatableAttributes->find(localName);
    return iterator != animatableAttributes->end() ? iterator->second : dom::NullQualifiedName();
  }

#if KRYS_DEBUG
  bool SVGElement::IsAnimatableAttribute(const QualifiedName &name) const noexcept
  {
    return AnimatableAttributeForName(name.LocalName().View()) == name && !FilterOutAnimatableAttribute(name);
  }

  bool SVGElement::FilterOutAnimatableAttribute(const QualifiedName &) const noexcept
  {
    return false;
  }
#endif

  css::MutableStyleProperties *SVGElement::AnimatedSMILStyleProperties() const noexcept
  {
    return _svgRareData ? _svgRareData->AnimatedSMILStyleProperties() : nullptr;
  }

  css::MutableStyleProperties &SVGElement::EnsureAnimatedSMILStyleProperties() noexcept
  {
    return EnsureSVGRareData().EnsureAnimatedSMILStyleProperties();
  }

  void SVGElement::SetUseOverrideComputedStyle(bool use) noexcept
  {
    if (_svgRareData)
    {
      _svgRareData->SetUseOverrideComputedStyle(use);
    }
  }

#pragma endregion

#pragma region Use element instances

  List<Ref<SVGElement>> SVGElement::Instances() const noexcept
  {
    return _svgRareData ? _svgRareData->Instances().Items() : List<Ref<SVGElement>> {};
  }

  void SVGElement::SetCorrespondingElement(SVGElement *correspondingElement) noexcept
  {
    if (auto *old = CorrespondingElement())
    {
      old->_svgRareData->Instances().Remove(*this);
    }
    if (_svgRareData || correspondingElement)
    {
      EnsureSVGRareData().SetCorrespondingElement(correspondingElement);
    }
    if (correspondingElement)
    {
      correspondingElement->EnsureSVGRareData().Instances().Add(*this);
    }
  }

  void SVGElement::InvalidateInstances() noexcept
  {
    if (InstanceUpdatesBlocked())
    {
      return;
    }
    for (auto &instance : Instances())
    {
      if (RefPtr<SVGUseElement> useElement = ShareRefPtr(instance->CorrespondingUseElement()))
      {
        useElement->InvalidateShadowTree();
      }
      instance->SetCorrespondingElement(nullptr);
    }
  }

  bool SVGElement::InstanceUpdatesBlocked() const noexcept
  {
    return _svgRareData && _svgRareData->InstanceUpdatesBlocked();
  }

  void SVGElement::SetInstanceUpdatesBlocked(bool blocked) noexcept
  {
    // Blocking twice means two blockers are nested, which isn't meant to happen.
    krys_assert(!blocked || !InstanceUpdatesBlocked());
    if (_svgRareData)
    {
      _svgRareData->SetInstanceUpdatesBlocked(blocked);
    }
  }

  void SVGElement::DidAddEventListener(const EventListener &listener) noexcept
  {
    StyledElement::DidAddEventListener(listener);
    if (dom::TreeTraversal::ContainingShadowRoot(*this))
    {
      return;
    }
    // The original's listeners are its instances' too.
    krys_debug_assert(!InstanceUpdatesBlocked());
    for (auto &instance : Instances())
    {
      krys_debug_assert(instance->CorrespondingElement() == this);
      krys_debug_assert(instance->IsInUserAgentShadowTree());
      instance->AddEventListener(
        listener.Type(), ShareRef(*listener.Callback()),
        AddEventListenerOptions {
          {listener.Capture()}, listener.Once(), listener.Passive(), listener.Signal()});
    }
  }

  void SVGElement::DidRemoveEventListener(const EventListener &listener) noexcept
  {
    StyledElement::DidRemoveEventListener(listener);
    if (dom::TreeTraversal::ContainingShadowRoot(*this))
    {
      return;
    }
    krys_debug_assert(!InstanceUpdatesBlocked());
    for (auto &instance : Instances())
    {
      krys_debug_assert(instance->CorrespondingElement() == this);
      krys_debug_assert(instance->IsInUserAgentShadowTree());
      instance->RemoveEventListener(listener.Type(), ShareRef(*listener.Callback()), listener.Capture());
    }
  }

#pragma endregion

#pragma region URL references

  List<Ref<SVGElement>> SVGElement::ReferencingElements() const noexcept
  {
    return _svgRareData ? _svgRareData->ReferencingElements().Items() : List<Ref<SVGElement>> {};
  }

  void SVGElement::AddReferencingElement(SVGElement &element) noexcept
  {
    EnsureSVGRareData().ReferencingElements().Add(element);
    auto &referencingRareData = element.EnsureSVGRareData();
    krys_assert(!referencingRareData.ReferenceTarget());
    referencingRareData.SetReferenceTarget(this);
  }

  void SVGElement::RemoveReferencingElement(SVGElement &element) noexcept
  {
    EnsureSVGRareData().ReferencingElements().Remove(element);
    element.EnsureSVGRareData().SetReferenceTarget(nullptr);
  }

  void SVGElement::RemoveElementReference() noexcept
  {
    if (auto *target = _svgRareData ? _svgRareData->ReferenceTarget() : nullptr)
    {
      target->RemoveReferencingElement(*this);
    }
  }

  List<WeakPtr<svg::ResourceElementClient>> SVGElement::ReferencingCSSClients() const noexcept
  {
    return _svgRareData ? _svgRareData->ReferencingCSSClients().WeakItems()
                        : List<WeakPtr<svg::ResourceElementClient>> {};
  }

  void SVGElement::AddReferencingCSSClient(svg::ResourceElementClient &client) noexcept
  {
    EnsureSVGRareData().ReferencingCSSClients().Add(client);
  }

  void SVGElement::RemoveReferencingCSSClient(svg::ResourceElementClient &client) noexcept
  {
    if (_svgRareData)
    {
      _svgRareData->ReferencingCSSClients().Remove(client);
    }
  }

  void SVGElement::BuildPendingResourcesIfNeeded() noexcept
  {
    if (!NeedsPendingResourceHandling() || !IsConnected() || IsInShadowTree())
    {
      return;
    }
    auto &treeScope = TreeScopeForSVGReferences();
    auto id = DOMStringAtom(Id());
    if (!treeScope.IsIdOfPendingSVGResource(id))
    {
      return;
    }

    // The elements that were waiting for the id build what they make from it, and their resource ancestors
    // repaint their clients.
    treeScope.MarkPendingSVGResourcesForRemoval(id);
    while (RefPtr<SVGElement> client = treeScope.TakeElementFromPendingSVGResourcesForRemovalMap(id))
    {
      krys_debug_assert(client->HasPendingResources());
      if (!client->HasPendingResources())
      {
        continue;
      }
      client->BuildPendingResource();
      if (client->BoxStyle())
      {
        client->MarkForLayout(dom::LayoutMark::NeedsLayout);
      }
      if (auto *renderer = client->Renderer())
      {
        for (auto &container : AncestorsOfType<LegacyRenderSVGResourceContainer>(*renderer))
        {
          container.MarkAllClientsForRepaint();
        }
      }
      treeScope.ClearHasPendingSVGResourcesIfPossible(*client);
    }
  }

#pragma endregion

#pragma region Tree changes

  void SVGElement::OnInsert() noexcept
  {
    StyledElement::OnInsert();
    html::FocusAlgorithms::AutofocusInsertionSteps(*this);

    // The insertion steps don't say whether the element is the root of the inserted tree; telling the parent
    // again about a child inserted with it changes nothing.
    if (!_hasInitializedRelativeLengthsState)
    {
      UpdateRelativeLengthsInformation();
    }
    else if (auto *parent = DynamicDowncast<SVGElement>(ParentNode()))
    {
      parent->UpdateRelativeLengthsInformationForChild(HasRelativeLengths(), *this);
    }
    // The pending resources that wait for the element's id are built in its post-connection steps.
  }

  void SVGElement::OnPostConnection() noexcept
  {
    StyledElement::OnPostConnection();
    BuildPendingResourcesIfNeeded();
  }

  void SVGElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    StyledElement::OnRemove(isSubtreeRoot, oldAncestor);

    if (isSubtreeRoot)
    {
      _hasRegisteredWithParentForRelativeLengths = false;
      if (auto *oldParent = DynamicDowncast<SVGElement>(oldAncestor))
      {
        oldParent->UpdateRelativeLengthsInformationForChild(false, *this);
      }
    }

    if (HasPendingResources())
    {
      TreeScopeForSVGReferences().RemoveElementFromPendingSVGResources(*this);
    }

    // The elements that referred to this one lose their target, and look for it again once the mutation is
    // done.
    if (oldAncestor.IsConnected())
    {
      auto &extensions = NodeDocument().SVGExtensions();
      if (_svgRareData)
      {
        for (auto &element : _svgRareData->ReferencingElements().Take())
        {
          extensions.AddElementToRebuild(*element);
          element->EnsureSVGRareData().SetReferenceTarget(nullptr);
          element->ClearTarget();
        }
      }
      extensions.RemoveElementToRebuild(*this);
    }
    InvalidateInstances();

    // An instance taken out of its <use> element's shadow tree is no longer one. Every node removed with the
    // subtree is told its subtree root's old parent.
    auto *oldShadowRoot = DynamicDowncast<web::ShadowRoot>(oldAncestor);
    if (oldShadowRoot && oldShadowRoot->Mode() == dom::ShadowRootMode::UserAgent)
    {
      SetCorrespondingElement(nullptr);
    }
  }

  void SVGElement::OnChildrenChanged() noexcept
  {
    StyledElement::OnChildrenChanged();
    if (!_nodeFlags.contains(dom::NodeFlag::IsParsingChildren))
    {
      InvalidateInstances();
    }
  }

  void SVGElement::FinishParsingChildren() noexcept
  {
    StyledElement::FinishParsingChildren();
    // The <use> elements that referred to the element before its children were parsed clone it again.
    if (!IsOutermostSVGSVGElement())
    {
      InvalidateInstances();
    }
  }

#pragma endregion

#pragma region Loading

  bool SVGElement::HaveLoadedRequiredResources() noexcept
  {
    for (auto *child = FirstChild(); child; child = child->NextSibling())
    {
      auto *svgChild = DynamicDowncast<SVGElement>(child);
      if (svgChild && !svgChild->HaveLoadedRequiredResources())
      {
        return false;
      }
    }
    return true;
  }

  void SVGElement::SendLoadEventIfPossible() noexcept
  {
    if (!IsConnected() || !NodeDocument().Frame() || !HaveLoadedRequiredResources())
    {
      return;
    }
    (void)DispatchEvent(*Event::Create(event_names::Load, false, false));
  }

#pragma endregion

  bool SVGElement::AccessKeyAction(bool sendMouseEvents) noexcept
  {
    (void)StyledElement::AccessKeyAction(sendMouseEvents);
    return DispatchSimulatedClick(nullptr, sendMouseEvents
                                             ? html::SimulatedClickMouseEventOptions::SendMouseUpDownEvents
                                             : html::SimulatedClickMouseEventOptions::SendNoEvents);
  }
}
