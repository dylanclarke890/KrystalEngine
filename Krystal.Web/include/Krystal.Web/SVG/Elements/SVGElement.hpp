#pragma once

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/HTML/Attributes/EventHandlerAttributes.hpp"
#include "Krystal.Web/HTML/Mixins/HTMLOrSVGOrMathMLElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwner.hpp"

namespace krys
{
  class AffineTransform;
}

namespace krys::web::css
{
  enum class ColorInterpolation : uint8;

  namespace computed
  {
    using ColorInterpolation = css::computed::ColorInterpolation;
  }
}

namespace krys::web
{
  class SVGAnimatedString;
  class SVGSvgElement;
  class SVGUseElement;

  namespace svg
  {
    class AnimatedProperty;
    class AttributeAnimator;
    class ConditionalProcessingAttributes;
    class ElementRareData;
    class PropertyAnimatorFactory;
    class PropertyRegistry;
    class ResourceElementClient;
    template <typename TOwner, typename... TBaseTypes>
    class PropertyOwnerRegistry;
  }
}

namespace krys::web::svg
{
  enum class ElementFlag : uint8
  {
    IsSvgGraphicsElement,
    IsSvgGeometryElement,
    IsSvgTextContentElement,
    IsSvgTextPositioningElement,
  };

  consteval ElementFlag MaxEnumValue(ElementFlag) noexcept
  {
    return ElementFlag::IsSvgTextPositioningElement;
  }

  using ElementFlags = EnumSet<ElementFlag>;

  enum class ElementInterface : uint8
  {
    None,
    A,
    Animate,
    AnimateMotion,
    AnimateTransform,
    Circle,
    ClipPath,
    Defs,
    Desc,
    Ellipse,
    FEBlend,
    FEColorMatrix,
    FEComponentTransfer,
    FEComposite,
    FEConvolveMatrix,
    FEDiffuseLighting,
    FEDisplacementMap,
    FEDistantLight,
    FEDropShadow,
    FEFlood,
    FEFuncA,
    FEFuncB,
    FEFuncG,
    FEFuncR,
    FEGaussianBlur,
    FEImage,
    FEMerge,
    FEMergeNode,
    FEMorphology,
    FEOffset,
    FEPointLight,
    FESpecularLighting,
    FESpotLight,
    FETile,
    FETurbulence,
    Filter,
    ForeignObject,
    G,
    Graphics,
    Geometry,
    Image,
    Line,
    LinearGradient,
    Marker,
    Mask,
    Metadata,
    MPath,
    Path,
    Pattern,
    Polygon,
    Polyline,
    RadialGradient,
    Rect,
    Script,
    Set,
    Stop,
    Switch,
    Style,
    Svg,
    Symbol,
    Text,
    TextPath,
    Title,
    TSpan,
    Unknown,
    Use,
    View,
  };

  consteval ElementInterface MaxEnumValue(ElementInterface) noexcept
  {
    return ElementInterface::View;
  }

  enum class AnimationMode : uint8;
  enum class CalcMode : uint8;

  /// @brief Which coordinate system an element's transform goes to: its viewport's (for `getCTM()`) or the
  /// document's viewport's (for `getScreenCTM()`).
  enum class TransformScope : bool
  {
    NearestViewport,
    Screen,
  };
}

namespace krys::web
{
  /// @brief An element in the SVG namespace: SVG 2's `SVGElement` interface, and what every SVG element has
  /// beyond it (the properties that reflect its attributes, its `<use>` instances, the elements that refer to
  /// it).
  /// @note Subclasses parse the attributes they reflect in `AttributeChanged`, then call their base's, and
  /// react to an attribute or the property reflecting it having changed in `SVGAttributeChanged`.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGElement
  class SVGElement : public StyledElement, public svg::PropertyOwner
  {
    KRYS_TYPE_CAST_TRAITS_ACCESS();
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGElement);

  protected:
    svg::ElementFlags _svgElementFlags;
    svg::ElementInterface _interface : EnumBitWidth<svg::ElementInterface> {svg::ElementInterface::None};

  private:
    const UniquePtr<svg::PropertyAnimatorFactory> _propertyAnimatorFactory;
    UniquePtr<svg::PropertyRegistry> _propertyRegistry;
    Ref<SVGAnimatedString> _className;

    UniquePtr<svg::ElementRareData> _svgRareData;

    // The children whose lengths, or whose descendants' lengths, are relative to the viewport.
    List<WeakPtr<SVGElement>> _childElementsWithRelativeLengths;
    bool _selfHasRelativeLengths : 1 {false};
    bool _hasRegisteredWithParentForRelativeLengths : 1 {false};
    bool _hasInitializedRelativeLengthsState : 1 {false};

  protected:
    SVGElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
               svg::ElementInterface interface, svg::ElementFlags flags = {},
               dom::NodeFlags nodeFlags = {}) noexcept;

    /// @brief For the elements whose only properties are `SVGElement`'s (`<script>` and unknown elements).
    SVGElement(Document &document, svg::ElementInterface interface, svg::ElementFlags flags = {},
               dom::NodeFlags nodeFlags = {}) noexcept;

  public:
    explicit SVGElement(Document &document) noexcept;

    ~SVGElement() noexcept override;

#pragma region SVGElement

    /// @brief The `className` attribute's object, which reflects the `class` attribute.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGElement__className
    KRYS_NODISCARD SVGAnimatedString &ClassNameAnimated() noexcept
    {
      return *_className;
    }

    /// @brief The current value of the `class` attribute's reflection.
    KRYS_NODISCARD DOMStringAtom ClassName() const noexcept;

    /// @brief The nearest ancestor `<svg>`, or null for the outermost `<svg>` element.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGElement__ownerSVGElement
    KRYS_NODISCARD SVGSvgElement *OwnerSVGElement() const noexcept;

    /// @brief The nearest ancestor that establishes an SVG viewport (an `<svg>`, or a `<symbol>` a `<use>`
    /// instances), or null for the outermost `<svg>` element.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGElement__viewportElement
    KRYS_NODISCARD SVGElement *ViewportElement() const noexcept;

#pragma endregion

#pragma region SVGElementInstance - https://svgwg.org/svg2-draft/struct.html#InterfaceSVGElementInstance

    /// @brief The element this one is an instance of, if it's in a `<use>` element's shadow tree.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGElementInstance__correspondingElement
    KRYS_NODISCARD SVGElement *CorrespondingElement() const noexcept;

    /// @brief The `<use>` element whose shadow tree this element is in, if any.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGElementInstance__correspondingUseElement
    KRYS_NODISCARD SVGUseElement *CorrespondingUseElement() const noexcept;

#pragma endregion

#pragma region HTMLOrSVGOrMathMLElement Mixin - https://html.spec.whatwg.org/#htmlorsvgormathmlelement

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-tabindex
    KRYS_NODISCARD int32 TabIndex() const noexcept
    {
      return html::mixins::HTMLOrSVGOrMathMLElement::TabIndex(*this);
    }

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-tabindex
    void TabIndex(int32 value) noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::TabIndex(*this, value);
    }

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-fe-autofocus
    KRYS_NODISCARD bool Autofocus() const noexcept
    {
      return html::mixins::HTMLOrSVGOrMathMLElement::Autofocus(*this);
    }

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-fe-autofocus
    void Autofocus(bool value) noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::Autofocus(*this, value);
    }

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-focus
    void Focus(const html::FocusOptions &options = {}) noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::Focus(*this, options);
    }

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-blur
    void Blur() noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::Blur(*this);
    }

#pragma endregion

#pragma region GlobalEventHandlers, DocumentAndElementEventHandlers - https://html.spec.whatwg.org/multipage/webappapis.html#event-handler-attributes

    KRYS_GLOBAL_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)
    KRYS_DOCUMENT_AND_ELEMENT_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)

#pragma endregion

#pragma region Element kinds

    /// @brief The element's interface, which its tag name selects.
    KRYS_NODISCARD svg::ElementInterface Interface() const noexcept
    {
      return _interface;
    }

    KRYS_NODISCARD virtual bool IsSVGAnimationElement() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsSMILElement() const noexcept
    {
      return false;
    }

    /// @brief Whether this is an `<svg>` element whose parent is an SVG element.
    KRYS_NODISCARD bool IsInnerSVGSVGElement() const noexcept;

    /// @brief Whether this is an `<svg>` element that starts an SVG document fragment: it has no parent, its
    /// parent isn't an SVG element or is a `<foreignObject>`, and it isn't in a `<use>` element's shadow
    /// tree.
    KRYS_NODISCARD bool IsOutermostSVGSVGElement() const noexcept;

    KRYS_NODISCARD virtual bool SupportsMarkers() const noexcept
    {
      return false;
    }

    /// @brief Whether the element's conditional processing attributes let it render.
    /// @see https://svgwg.org/svg2-draft/struct.html#ConditionalProcessing
    KRYS_NODISCARD virtual bool IsValid() const noexcept
    {
      return true;
    }

#pragma endregion

#pragma region Geometry

    /// @brief The transform from the element's user space to its viewport's (`NearestViewport`) or to the
    /// document's viewport (`Screen`). Only graphics elements and a few others have one.
    KRYS_NODISCARD virtual AffineTransform
      LocalCoordinateSpaceTransform(svg::TransformScope scope) const noexcept;

    KRYS_NODISCARD virtual AffineTransform *EnsureSupplementalTransform() noexcept
    {
      return nullptr;
    }

    KRYS_NODISCARD virtual AffineTransform *SupplementalTransform() const noexcept
    {
      return nullptr;
    }

    /// @brief The object bounding box of a rendered graphics element, in its renderer's local coordinates.
    KRYS_NODISCARD Maybe<RectF> GetBoundingBox() const noexcept;

    /// @brief Whether the element's renderer is one inside an SVG renderer tree (not the outermost `<svg>`'s
    /// box), whose bounds come from SVG geometry rather than the box model.
    KRYS_NODISCARD bool HasAssociatedSVGLayoutBox() const noexcept;

    /// @brief Whether the element or one of its descendants has lengths relative to the viewport.
    KRYS_NODISCARD bool HasRelativeLengths() const noexcept;

#pragma endregion

#pragma region Style

    /// @brief The style the element is painted with: its renderer's, or if it has none its computed style,
    /// which it only lacks while it's not in the document.
    KRYS_NODISCARD const css::ComputedStyle *PaintedStyle() const noexcept;

    /// @brief The colour space the element's filter effects operate in: its `color-interpolation-filters`.
    KRYS_NODISCARD css::computed::ColorInterpolation GetColorInterpolation() const noexcept;

    using Node::ComputedStyle;

    /// @brief The element's computed style, or, while a SMIL animation asks for it, its style without the
    /// animations (the base value they animate from).
    KRYS_NODISCARD const css::ComputedStyle *
      ComputedStyle(const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept final;

    KRYS_NODISCARD Maybe<css::ResolvedStyle>
      ResolveCustomStyle(const css::StyleResolutionContext &resolutionContext,
                         const css::ComputedStyle *shadowHostStyle) noexcept override;

    void SetPresentationalHintStyleIsDirty() noexcept;

    void UpdateSVGRendererForElementChange() noexcept;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept override;

#pragma endregion

#pragma region Properties

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGElement>;

    KRYS_NODISCARD const svg::PropertyRegistry &GetPropertyRegistry() const noexcept
    {
      return *_propertyRegistry;
    }

    KRYS_NODISCARD const SVGElement *AttributeContextElement() const noexcept override
    {
      return this;
    }

    /// @brief Reacts to the attribute @p attributeName, or the property that reflects it, having changed.
    virtual void SVGAttributeChanged(const QualifiedName &attributeName) noexcept;

    void CommitPropertyChange(svg::Property *property) noexcept override;

    void CommitPropertyChange(svg::AnimatedProperty &animatedProperty) noexcept;

    /// @brief Writes the property that reflects @p name back to the attribute, if it has changed.
    void SynchronizeSVGAttribute(const QualifiedName &name) noexcept;

    /// @brief Writes the properties that have changed back to the attributes they reflect.
    void SynchronizeAllSVGAttributes() noexcept;

    void SetAnimatedSVGAttributesAreDirty() noexcept;

    /// @brief Detaches the element's properties' DOM objects (`SVGLength` and so on) from it.
    void DetachAllProperties() noexcept;

    KRYS_NODISCARD bool IsAnimatedPropertyAttribute(const QualifiedName &attributeName) const noexcept;

    KRYS_NODISCARD svg::ConditionalProcessingAttributes &ConditionalProcessingAttributes() noexcept;

    KRYS_NODISCARD svg::ConditionalProcessingAttributes *
      ConditionalProcessingAttributesIfExists() const noexcept;

#pragma endregion

#pragma region SMIL animation

    /// @brief Whether a SMIL animation can animate @p attributeName: a presentation attribute or a property.
    KRYS_NODISCARD bool IsAnimatedAttribute(const QualifiedName &attributeName) const noexcept;

    /// @brief Whether animating @p attributeName animates a property in the element's style.
    KRYS_NODISCARD bool IsAnimatedStyleAttribute(const QualifiedName &attributeName) const noexcept;

    KRYS_NODISCARD svg::PropertyAnimatorFactory &PropertyAnimatorFactory() noexcept
    {
      return *_propertyAnimatorFactory;
    }

    /// @brief The animator for @p attributeName, shared with the element's instances, or null if it can't be
    /// animated.
    KRYS_NODISCARD RefPtr<svg::AttributeAnimator> CreateAnimator(const QualifiedName &attributeName,
                                                                 svg::AnimationMode animationMode,
                                                                 svg::CalcMode calcMode, bool isAccumulated,
                                                                 bool isAdditive) noexcept;

    void AnimatorWillBeDeleted(const QualifiedName &attributeName) noexcept;

    /// @brief The animatable attribute named @p localName, or the null name if there's none.
    KRYS_NODISCARD static QualifiedName AnimatableAttributeForName(DOMStringView localName) noexcept;

#if KRYS_DEBUG
    KRYS_NODISCARD bool IsAnimatableAttribute(const QualifiedName &name) const noexcept;
#endif

    KRYS_NODISCARD css::MutableStyleProperties *AnimatedSMILStyleProperties() const noexcept;

    KRYS_NODISCARD css::MutableStyleProperties &EnsureAnimatedSMILStyleProperties() noexcept;

    /// @brief Makes `ComputedStyle` give the style without SMIL animations, or the style again.
    void SetUseOverrideComputedStyle(bool use) noexcept;

#pragma endregion

#pragma region Use element instances

    class InstanceInvalidationGuard;
    class InstanceUpdateBlocker;

    /// @brief The clones made of the element in the shadow trees of `<use>` elements.
    KRYS_NODISCARD List<Ref<SVGElement>> Instances() const noexcept;

    /// @brief Makes this element an instance of @p correspondingElement, or of none.
    void SetCorrespondingElement(SVGElement *correspondingElement) noexcept;

    /// @brief Has the `<use>` elements showing the element's instances clone it again.
    void InvalidateInstances() noexcept;

    KRYS_NODISCARD bool InstanceUpdatesBlocked() const noexcept;

    void SetInstanceUpdatesBlocked(bool blocked) noexcept;

#pragma endregion

#pragma region URL references

    /// @brief The elements whose URL references (`href`) resolve to this one.
    KRYS_NODISCARD List<Ref<SVGElement>> ReferencingElements() const noexcept;

    /// @brief Records that @p element's URL reference resolves to this element.
    void AddReferencingElement(SVGElement &element) noexcept;

    void RemoveReferencingElement(SVGElement &element) noexcept;

    /// @brief Forgets the element this one's URL reference resolves to.
    void RemoveElementReference() noexcept;

    /// @brief The renderers whose properties refer to this element by URL.
    KRYS_NODISCARD List<WeakPtr<svg::ResourceElementClient>> ReferencingCSSClients() const noexcept;

    void AddReferencingCSSClient(svg::ResourceElementClient &client) noexcept;

    void RemoveReferencingCSSClient(svg::ResourceElementClient &client) noexcept;

    /// @brief Whether the element waits for ids as a pending resource of its tree scope.
    KRYS_NODISCARD bool HasPendingResources() const noexcept
    {
      return _nodeFlags.contains(dom::NodeFlag::HasPendingResources);
    }

    void SetHasPendingResources() noexcept
    {
      _nodeFlags.Add(dom::NodeFlag::HasPendingResources);
    }

    void ClearHasPendingResources() noexcept
    {
      _nodeFlags.Remove(dom::NodeFlag::HasPendingResources);
    }

    /// @brief Rebuilds what the element made from the resources it was waiting for, now that an element has
    /// taken their id.
    virtual void BuildPendingResource() noexcept
    {
    }

#pragma endregion

#pragma region Loading

    /// @brief Whether the element's and its descendants' external resources have loaded.
    KRYS_NODISCARD virtual bool HaveLoadedRequiredResources() noexcept;

    /// @brief Fires `load` at the element if it's connected, in a document with a frame, and its required
    /// resources have loaded.
    void SendLoadEventIfPossible() noexcept;

#pragma endregion

  protected:
    /// @brief The attribute change steps of SVG elements, run for every change to one of the element's
    /// attributes. Overrides parse the attributes they reflect, then call their base's.
    /// @param oldValue The previous value, or null if the attribute was added.
    /// @param value The new value, or null if the attribute was removed.
    virtual void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                  Maybe<DOMStringView> value) noexcept;

    KRYS_NODISCARD bool
      HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                         const DOMStringAtom &namespaceURI) const noexcept override;

    void CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                const DOMStringAtom &namespaceURI, DOMStringView value,
                                                css::MutableStyleProperties &style) noexcept override;

    void OnInsert() noexcept override;

    void OnPostConnection() noexcept override;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept override;

    void OnChildrenChanged() noexcept override;

    void FinishParsingChildren() noexcept override;

    /// @brief Focuses the element if it's focusable, and clicks it, as in Chrome.
    bool AccessKeyAction(bool sendMouseEvents) noexcept override;

    void DidAddEventListener(const EventListener &listener) noexcept override;

    void DidRemoveEventListener(const EventListener &listener) noexcept override;

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &style) noexcept override;

    /// @brief Whether its parent is an SVG element, as those of the elements rendered inside SVG are.
    /// @see https://svgwg.org/svg2-draft/extend.html#PrivateElementsAndAttribute
    KRYS_NODISCARD bool HasSVGParent() const noexcept;

    KRYS_NODISCARD virtual bool NeedsPendingResourceHandling() const noexcept
    {
      return true;
    }

    KRYS_NODISCARD virtual bool SelfHasRelativeLengths() const noexcept
    {
      return false;
    }

    /// @brief Works out again whether the element's own lengths are relative, telling its ancestors.
    void UpdateRelativeLengthsInformation() noexcept;

    void UpdateRelativeLengthsInformationForChild(bool hasRelativeLengths, SVGElement &child) noexcept;

#if KRYS_DEBUG
    KRYS_NODISCARD virtual bool FilterOutAnimatableAttribute(const QualifiedName &name) const noexcept;
#endif

    KRYS_NODISCARD svg::ElementRareData &EnsureSVGRareData() noexcept;

#pragma region Type Checks

    KRYS_NODISCARD bool IsSVGAElement() const noexcept
    {
      return _interface == svg::ElementInterface::A;
    }

    KRYS_NODISCARD bool IsSVGCircleElement() const noexcept
    {
      return _interface == svg::ElementInterface::Circle;
    }

    KRYS_NODISCARD bool IsSVGClipPathElement() const noexcept
    {
      return _interface == svg::ElementInterface::ClipPath;
    }

    KRYS_NODISCARD bool IsSVGDefsElement() const noexcept
    {
      return _interface == svg::ElementInterface::Defs;
    }

    KRYS_NODISCARD bool IsSVGDescElement() const noexcept
    {
      return _interface == svg::ElementInterface::Desc;
    }

    KRYS_NODISCARD bool IsSVGEllipseElement() const noexcept
    {
      return _interface == svg::ElementInterface::Ellipse;
    }

    KRYS_NODISCARD bool IsSVGFEBlendElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEBlend;
    }

    KRYS_NODISCARD bool IsSVGFEColorMatrixElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEColorMatrix;
    }

    KRYS_NODISCARD bool IsSVGFEComponentTransferElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEComponentTransfer;
    }

    KRYS_NODISCARD bool IsSVGFECompositeElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEComposite;
    }

    KRYS_NODISCARD bool IsSVGFEConvolveMatrixElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEConvolveMatrix;
    }

    KRYS_NODISCARD bool IsSVGFEDiffuseLightingElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEDiffuseLighting;
    }

    KRYS_NODISCARD bool IsSVGFEDisplacementMapElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEDisplacementMap;
    }

    KRYS_NODISCARD bool IsSVGFEDistantLightElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEDistantLight;
    }

    KRYS_NODISCARD bool IsSVGFEDropShadowElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEDropShadow;
    }

    KRYS_NODISCARD bool IsSVGFEFloodElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEFlood;
    }

    KRYS_NODISCARD bool IsSVGFEFuncAElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEFuncA;
    }

    KRYS_NODISCARD bool IsSVGFEFuncBElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEFuncB;
    }

    KRYS_NODISCARD bool IsSVGFEFuncGElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEFuncG;
    }

    KRYS_NODISCARD bool IsSVGFEFuncRElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEFuncR;
    }

    KRYS_NODISCARD bool IsSVGFEGaussianBlurElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEGaussianBlur;
    }

    KRYS_NODISCARD bool IsSVGFEImageElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEImage;
    }

    KRYS_NODISCARD bool IsSVGFEMergeElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEMerge;
    }

    KRYS_NODISCARD bool IsSVGFEMergeNodeElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEMergeNode;
    }

    KRYS_NODISCARD bool IsSVGFEMorphologyElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEMorphology;
    }

    KRYS_NODISCARD bool IsSVGFEOffsetElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEOffset;
    }

    KRYS_NODISCARD bool IsSVGFEPointLightElement() const noexcept
    {
      return _interface == svg::ElementInterface::FEPointLight;
    }

    KRYS_NODISCARD bool IsSVGFESpecularLightingElement() const noexcept
    {
      return _interface == svg::ElementInterface::FESpecularLighting;
    }

    KRYS_NODISCARD bool IsSVGFESpotLightElement() const noexcept
    {
      return _interface == svg::ElementInterface::FESpotLight;
    }

    KRYS_NODISCARD bool IsSVGFETileElement() const noexcept
    {
      return _interface == svg::ElementInterface::FETile;
    }

    KRYS_NODISCARD bool IsSVGFETurbulenceElement() const noexcept
    {
      return _interface == svg::ElementInterface::FETurbulence;
    }

    KRYS_NODISCARD bool IsSVGFilterElement() const noexcept
    {
      return _interface == svg::ElementInterface::Filter;
    }

    /// @brief Whether the element is a filter primitive.
    KRYS_NODISCARD virtual bool IsFilterEffect() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD bool IsSVGForeignObjectElement() const noexcept
    {
      return _interface == svg::ElementInterface::ForeignObject;
    }

    KRYS_NODISCARD bool IsSVGGElement() const noexcept
    {
      return _interface == svg::ElementInterface::G;
    }

    KRYS_NODISCARD bool IsSVGGeometryElement() const noexcept
    {
      return _svgElementFlags.contains(svg::ElementFlag::IsSvgGeometryElement);
    }

    KRYS_NODISCARD bool IsSVGGraphicsElement() const noexcept
    {
      return _svgElementFlags.contains(svg::ElementFlag::IsSvgGraphicsElement);
    }

    KRYS_NODISCARD bool IsSVGImageElement() const noexcept
    {
      return _interface == svg::ElementInterface::Image;
    }

    KRYS_NODISCARD bool IsSVGLineElement() const noexcept
    {
      return _interface == svg::ElementInterface::Line;
    }

    KRYS_NODISCARD bool IsSVGLinearGradientElement() const noexcept
    {
      return _interface == svg::ElementInterface::LinearGradient;
    }

    KRYS_NODISCARD bool IsSVGMarkerElement() const noexcept
    {
      return _interface == svg::ElementInterface::Marker;
    }

    KRYS_NODISCARD bool IsSVGMaskElement() const noexcept
    {
      return _interface == svg::ElementInterface::Mask;
    }

    KRYS_NODISCARD bool IsSVGMetadataElement() const noexcept
    {
      return _interface == svg::ElementInterface::Metadata;
    }

    KRYS_NODISCARD bool IsSVGPathElement() const noexcept
    {
      return _interface == svg::ElementInterface::Path;
    }

    KRYS_NODISCARD bool IsSVGPatternElement() const noexcept
    {
      return _interface == svg::ElementInterface::Pattern;
    }

    KRYS_NODISCARD bool IsSVGPolygonElement() const noexcept
    {
      return _interface == svg::ElementInterface::Polygon;
    }

    KRYS_NODISCARD bool IsSVGPolylineElement() const noexcept
    {
      return _interface == svg::ElementInterface::Polyline;
    }

    KRYS_NODISCARD bool IsSVGRadialGradientElement() const noexcept
    {
      return _interface == svg::ElementInterface::RadialGradient;
    }

    KRYS_NODISCARD bool IsSVGRectElement() const noexcept
    {
      return _interface == svg::ElementInterface::Rect;
    }

    KRYS_NODISCARD bool IsSVGScriptElement() const noexcept
    {
      return _interface == svg::ElementInterface::Script;
    }

    KRYS_NODISCARD bool IsSVGStopElement() const noexcept
    {
      return _interface == svg::ElementInterface::Stop;
    }

    KRYS_NODISCARD bool IsSVGStyleElement() const noexcept
    {
      return _interface == svg::ElementInterface::Style;
    }

    KRYS_NODISCARD bool IsSVGSvgElement() const noexcept
    {
      return _interface == svg::ElementInterface::Svg;
    }

    KRYS_NODISCARD bool IsSVGSwitchElement() const noexcept
    {
      return _interface == svg::ElementInterface::Switch;
    }

    KRYS_NODISCARD bool IsSVGSymbolElement() const noexcept
    {
      return _interface == svg::ElementInterface::Symbol;
    }

    KRYS_NODISCARD bool IsSVGTextContentElement() const noexcept
    {
      return _svgElementFlags.contains(svg::ElementFlag::IsSvgTextContentElement);
    }

    KRYS_NODISCARD bool IsSVGTextElement() const noexcept
    {
      return _interface == svg::ElementInterface::Text;
    }

    KRYS_NODISCARD bool IsSVGTextPathElement() const noexcept
    {
      return _interface == svg::ElementInterface::TextPath;
    }

    KRYS_NODISCARD bool IsSVGTextPositioningElement() const noexcept
    {
      return _svgElementFlags.contains(svg::ElementFlag::IsSvgTextPositioningElement);
    }

    KRYS_NODISCARD bool IsSVGTitleElement() const noexcept
    {
      return _interface == svg::ElementInterface::Title;
    }

    KRYS_NODISCARD bool IsSVGTSpanElement() const noexcept
    {
      return _interface == svg::ElementInterface::TSpan;
    }

    // NOTE: SVGUnknownElement type check is not needed here as Node already has it.

    KRYS_NODISCARD bool IsSVGUseElement() const noexcept
    {
      return _interface == svg::ElementInterface::Use;
    }

    KRYS_NODISCARD bool IsSVGViewElement() const noexcept
    {
      return _interface == svg::ElementInterface::View;
    }

#pragma endregion

  private:
    void WillRecalcStyle(EnumSet<css::StyleChange> change) noexcept override;

    void OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                            Maybe<DOMStringView> value, const DOMStringAtom &namespaceURI) noexcept final;

    /// @brief Forgets the target of the element's URL reference, as it left the document.
    virtual void ClearTarget() noexcept
    {
    }

    void BuildPendingResourcesIfNeeded() noexcept;
  };

  /// @brief Invalidates the element's instances when it goes out of scope.
  class SVGElement::InstanceInvalidationGuard
  {
    KRYS_NON_COPY_MOVABLE(InstanceInvalidationGuard);

  private:
    Ref<SVGElement> _element;

  public:
    explicit InstanceInvalidationGuard(SVGElement &element) noexcept : _element(ShareRef(element))
    {
    }

    ~InstanceInvalidationGuard() noexcept
    {
      _element->InvalidateInstances();
    }
  };

  /// @brief Keeps the element's instances from being invalidated while it's in scope.
  class SVGElement::InstanceUpdateBlocker
  {
    KRYS_NON_COPY_MOVABLE(InstanceUpdateBlocker);

  private:
    Ref<SVGElement> _element;

  public:
    explicit InstanceUpdateBlocker(SVGElement &element) noexcept : _element(ShareRef(element))
    {
      _element->SetInstanceUpdatesBlocked(true);
    }

    ~InstanceUpdateBlocker() noexcept
    {
      _element->SetInstanceUpdatesBlocked(false);
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGElement)
  KRYS_NODISCARD static bool IsType(const krys::web::Node &target) noexcept
  {
    return target.IsSVGElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
