/*
 * Copyright (C) 2004, 2005, 2006, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2009-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2013 Samsung Electronics. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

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
  class SVGElementRareData;
  class SVGSvgElement;
  class SVGUseElement;

  namespace svg
  {
    class AnimatedProperty;
    class AttributeAnimator;
    class ConditionalProcessingAttributes;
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
  /// @brief An element in the SVG namespace.
  /// @note Subclasses react to their attributes in `AttributeChanged` (parsing them into their properties,
  /// then calling their base's), and to an attribute or a property having changed in `SVGAttributeChanged`.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGElement
  class SVGElement : public StyledElement, public svg::PropertyOwner
  {
    KRYS_TYPE_CAST_TRAITS_ACCESS();
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGElement);

  protected:
    svg::ElementFlags _svgElementFlags;
    svg::ElementInterface _interface : EnumBitWidth<svg::ElementInterface> {svg::ElementInterface::None};

  private:
    UniquePtr<SVGElementRareData> _svgRareData;

    List<WeakPtr<SVGElement>> _childElementsWithRelativeLengths;
    bool _hasRegisteredWithParentForRelativeLengths : 1 {false};
    bool _selfHasRelativeLengths : 1 {false};
    bool _hasInitializedRelativeLengthsState : 1 {false};

    const UniquePtr<svg::PropertyAnimatorFactory> _propertyAnimatorFactory;

    UniquePtr<svg::PropertyRegistry> _propertyRegistry;
    Ref<SVGAnimatedString> _className;

  protected:
    SVGElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
               svg::ElementInterface interface, svg::ElementFlags flags = svg::ElementFlags {},
               dom::NodeFlags nodeFlags = dom::NodeFlags {}) noexcept;

    // For the elements whose only properties are SVGElement's (script and unknown elements).
    SVGElement(Document &document, svg::ElementInterface interface,
               svg::ElementFlags flags = svg::ElementFlags {},
               dom::NodeFlags nodeFlags = dom::NodeFlags {}) noexcept;

  public:
    explicit SVGElement(Document &document) noexcept;

    ~SVGElement() noexcept override;

    /// @brief The element's interface, which its tag name selects.
    KRYS_NODISCARD svg::ElementInterface Interface() const noexcept
    {
      return _interface;
    }

    /// @brief The colour space the element's filter effects operate in: its `color-interpolation-filters`.
    KRYS_NODISCARD css::computed::ColorInterpolation GetColorInterpolation() const noexcept;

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

    KRYS_NODISCARD virtual bool IsSVGAnimationElement() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsSMILElement() const noexcept
    {
      return false;
    }

    /// @brief Whether this is an `<svg>` element inside another SVG element.
    KRYS_NODISCARD bool IsInnerSVGSVGElement() const noexcept;

    /// @brief Whether this is an `<svg>` element that establishes an SVG document fragment: it has no parent
    /// node, its parent isn't an SVG element, or its parent is a `<foreignObject>`.
    KRYS_NODISCARD bool IsOutermostSVGSVGElement() const noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGElement__ownerSVGElement
    KRYS_NODISCARD SVGSvgElement *OwnerSVGElement() const noexcept;

    enum class ViewportElementType : uint8
    {
      Any,        // Returns first SVGSVGElement, SVGImageElement, or symbol
      SVGSVGOnly, // Returns only SVGSVGElement
    };

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGElement__viewportElement
    KRYS_NODISCARD SVGElement *
      ViewportElement(ViewportElementType type = ViewportElementType::Any) const noexcept;

    KRYS_NODISCARD virtual bool SupportsMarkers() const noexcept
    {
      return false;
    }

    /// @brief Whether the element or one of its descendants has lengths relative to the viewport.
    KRYS_NODISCARD bool HasRelativeLengths() const noexcept;

    KRYS_NODISCARD bool InstanceUpdatesBlocked() const noexcept;

    void SetInstanceUpdatesBlocked(bool value) noexcept;

    KRYS_NODISCARD virtual AffineTransform LocalCoordinateSpaceTransform(svg::TransformScope) const noexcept;

    // For SVGTests
    KRYS_NODISCARD virtual bool IsValid() const noexcept
    {
      return true;
    }

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &) const noexcept override;

    /// @brief Reacts to the attribute @p attributeName, or the property that reflects it, having changed.
    virtual void SVGAttributeChanged(const QualifiedName &attributeName) noexcept;

    void SendLoadEventIfPossible() noexcept;

    KRYS_NODISCARD virtual AffineTransform *EnsureSupplementalTransform() noexcept
    {
      return nullptr;
    }

    KRYS_NODISCARD virtual AffineTransform *SupplementalTransform() const noexcept
    {
      return nullptr;
    }

    void SetAnimatedSVGAttributesAreDirty() noexcept;

    void SetPresentationalHintStyleIsDirty() noexcept;

    void UpdateSVGRendererForElementChange() noexcept;

    /// @brief The object bounding box of a rendered graphics element, in its renderer's local coordinates.
    KRYS_NODISCARD Maybe<RectF> GetBoundingBox() const noexcept;

    /// @brief Whether the element's renderer is one inside an SVG renderer tree (not the outermost `<svg>`'s
    /// box), whose bounds come from SVG geometry rather than the box model.
    KRYS_NODISCARD bool HasAssociatedSVGLayoutBox() const noexcept;

    /// @brief The element's instances: the clones made of it in the shadow trees of `<use>` elements.
    KRYS_NODISCARD List<Ref<SVGElement>> Instances() const noexcept;

    KRYS_NODISCARD List<Ref<SVGElement>> ReferencingElements() const noexcept;

    KRYS_NODISCARD List<WeakPtr<svg::ResourceElementClient>> ReferencingCSSClients() const noexcept;

    void AddReferencingCSSClient(svg::ResourceElementClient &) noexcept;

    void RemoveReferencingCSSClient(svg::ResourceElementClient &) noexcept;

    void AddReferencingElement(SVGElement &element) noexcept;

    void RemoveReferencingElement(SVGElement &element) noexcept;

    void RemoveElementReference() noexcept;

    /// @brief The element this is an instance of, if it's in a `<use>` element's shadow tree.
    KRYS_NODISCARD SVGElement *CorrespondingElement() const noexcept;

    KRYS_NODISCARD SVGUseElement *CorrespondingUseElement() const noexcept;

    void SetCorrespondingElement(SVGElement *correspondingElement) noexcept;

    KRYS_NODISCARD virtual bool HaveLoadedRequiredResources() noexcept;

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

    KRYS_NODISCARD Maybe<css::ResolvedStyle>
      ResolveCustomStyle(const css::StyleResolutionContext &resolutionContext,
                         const css::ComputedStyle *shadowHostStyle) noexcept override;

    /// @brief The animatable attribute named @p localName, or the null name if there's none.
    KRYS_NODISCARD static QualifiedName AnimatableAttributeForName(DOMStringView localName) noexcept;
#if KRYS_DEBUG
    KRYS_NODISCARD bool IsAnimatableAttribute(const QualifiedName &) const noexcept;
#endif

    KRYS_NODISCARD css::MutableStyleProperties *AnimatedSMILStyleProperties() const noexcept;

    KRYS_NODISCARD css::MutableStyleProperties &EnsureAnimatedSMILStyleProperties() noexcept;

    void SetUseOverrideComputedStyle(bool) noexcept;

    void CallClearTarget() noexcept
    {
      ClearTarget();
    }

    class InstanceInvalidationGuard;
    class InstanceUpdateBlocker;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGElement>;

    KRYS_NODISCARD const svg::PropertyRegistry &GetPropertyRegistry() const noexcept
    {
      return *_propertyRegistry;
    }

    void DetachAllProperties() noexcept;

    KRYS_NODISCARD bool IsAnimatedPropertyAttribute(const QualifiedName &attributeName) const noexcept;

    KRYS_NODISCARD bool IsAnimatedAttribute(const QualifiedName &attributeName) const noexcept;

    KRYS_NODISCARD bool IsAnimatedStyleAttribute(const QualifiedName &attributeName) const noexcept;

    /// @brief Writes the property that reflects @p name back to the attribute, if it has changed.
    void SynchronizeSVGAttribute(const QualifiedName &name) noexcept;

    /// @brief Writes the properties that have changed back to the attributes they reflect.
    void SynchronizeAllSVGAttributes() noexcept;

    void CommitPropertyChange(svg::Property *property) noexcept override;

    void CommitPropertyChange(svg::AnimatedProperty &animatedProperty) noexcept;

    KRYS_NODISCARD svg::PropertyAnimatorFactory &PropertyAnimatorFactory() noexcept
    {
      return *_propertyAnimatorFactory;
    }

    KRYS_NODISCARD RefPtr<svg::AttributeAnimator> CreateAnimator(const QualifiedName &, svg::AnimationMode,
                                                                 svg::CalcMode, bool isAccumulated,
                                                                 bool isAdditive) noexcept;

    void AnimatorWillBeDeleted(const QualifiedName &) noexcept;

    using Node::ComputedStyle;

    KRYS_NODISCARD const css::ComputedStyle *
      ComputedStyle(const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept final;

    KRYS_NODISCARD const SVGElement *AttributeContextElement() const noexcept override
    {
      return this;
    }

    // These are needed for the RenderTree, animation and DOM.
    KRYS_NODISCARD DOMStringAtom ClassName() const noexcept;

    KRYS_NODISCARD SVGAnimatedString &ClassNameAnimated() noexcept
    {
      return *_className;
    }

    KRYS_NODISCARD svg::ConditionalProcessingAttributes &ConditionalProcessingAttributes() noexcept;

    KRYS_NODISCARD svg::ConditionalProcessingAttributes *
      ConditionalProcessingAttributesIfExists() const noexcept;

    void InvalidateInstances() noexcept;

    /// @brief The property a presentation attribute maps to, or `PropertyId::Invalid` if the attribute isn't
    /// one.
    /// @see https://svgwg.org/svg2-draft/styling.html#PresentationAttributes
    KRYS_NODISCARD static css::PropertyId
      CssPropertyIdForSVGAttributeName(const DOMStringAtom &localName,
                                       const DOMStringAtom &namespaceURI) noexcept;

  protected:
    void FinishParsingChildren() noexcept override;

#if KRYS_DEBUG
    KRYS_NODISCARD virtual bool FilterOutAnimatableAttribute(const QualifiedName &) const noexcept;
#endif

    /// @brief The attribute change steps of SVG elements, run for every change to one of the element's
    /// attributes. Overrides parse the attributes they reflect, then call their base's.
    /// @param oldValue The previous value, or null if the attribute was added.
    /// @param value The new value, or null if the attribute was removed.
    virtual void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                  Maybe<DOMStringView> value) noexcept;

    KRYS_NODISCARD SVGElementRareData &EnsureSVGRareData() noexcept;

    KRYS_NODISCARD bool
      HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                         const DOMStringAtom &namespaceURI) const noexcept override;

    void CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                const DOMStringAtom &namespaceURI, DOMStringView value,
                                                css::MutableStyleProperties &style) noexcept override;

    void OnInsert() noexcept override;

    /// @brief Focuses the element if it's focusable, and clicks it, as in Chrome.
    bool AccessKeyAction(bool sendMouseEvents) noexcept override;

    void OnPostConnection() noexcept override;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept override;

    void DidAddEventListener(const EventListener &listener) noexcept override;

    void DidRemoveEventListener(const EventListener &listener) noexcept override;

    KRYS_NODISCARD virtual bool NeedsPendingResourceHandling() const noexcept
    {
      return true;
    }

    void OnChildrenChanged() noexcept override;

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept override;

    KRYS_NODISCARD virtual bool SelfHasRelativeLengths() const noexcept
    {
      return false;
    }

    void UpdateRelativeLengthsInformation() noexcept;

    void UpdateRelativeLengthsInformationForChild(bool hasRelativeLengths, SVGElement &element) noexcept;

  public:
#pragma region GlobalEventHandlers, DocumentAndElementEventHandlers - https://html.spec.whatwg.org/multipage/webappapis.html#event-handler-attributes

    KRYS_GLOBAL_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)
    KRYS_DOCUMENT_AND_ELEMENT_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)

#pragma endregion

  protected:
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
    void WillRecalcStyle(EnumSet<css::StyleChange>) noexcept override;

    void OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                            Maybe<DOMStringView> value, const DOMStringAtom &namespaceURI) noexcept final;

    virtual void ClearTarget() noexcept
    {
    }

    void BuildPendingResourcesIfNeeded() noexcept;
  };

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
