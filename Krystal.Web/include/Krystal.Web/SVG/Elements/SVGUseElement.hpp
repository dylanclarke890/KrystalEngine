#pragma once

#include "Krystal.Web/Loader/Cache/CachedResourceHandle.hpp"
#include "Krystal.Web/Loader/Cache/CachedSVGDocumentClient.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web
{
  class CachedSVGDocument;

  /// @brief The `<use>` element: a copy of its referenced element, cloned into its use-element shadow tree
  /// (as element instances) and kept in step with the original.
  /// @see https://svgwg.org/svg2-draft/struct.html#UseElement
  class SVGUseElement final : public SVGGraphicsElement,
                              public SVGURIReference,
                              private CachedSVGDocumentClient
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGUseElement);

  private:
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;

    // The other file the `href` points into, while it's loading or loaded.
    CachedResourceHandle<CachedSVGDocument> _externalDocument;
    bool _shadowTreeNeedsUpdate {true};
    bool _haveFiredLoadEvent {false};
    bool _errorOccurred {false};

  public:
    explicit SVGUseElement(Document &document) noexcept;

    ~SVGUseElement() noexcept override;

#pragma region SVGUseElement

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGUseElement__x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGUseElement__y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGUseElement__width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGUseElement__height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

    /// @brief The instance root, the shadow root's first child; null without a shadow tree.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGUseElement__instanceRoot
    KRYS_NODISCARD RefPtr<SVGElement> InstanceRoot() const noexcept;

    /// @brief The instance root, as `instanceRoot`.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGUseElement__animatedInstanceRoot
    KRYS_NODISCARD RefPtr<SVGElement> AnimatedInstanceRoot() const noexcept
    {
      return InstanceRoot();
    }

#pragma endregion

    KRYS_NODISCARD const svg::Length &X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Width() const noexcept
    {
      return _width->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Height() const noexcept
    {
      return _height->CurrentValue();
    }

    /// @brief Marks the shadow tree to be built again, and those of the uses that instance this one.
    void InvalidateShadowTree() noexcept;

    void UpdateUserAgentShadowTree() noexcept final;

    /// @brief The instance root, when it's an element a `<use>` in a `<clipPath>` may reference directly: a
    /// basic shape, `<path>` or `<text>`.
    /// @see https://drafts.csswg.org/css-masking-1/#ClipPathElement
    KRYS_NODISCARD RefPtr<SVGElement> ClipChild() const noexcept;

    /// @brief `ClipChild()`'s renderer.
    KRYS_NODISCARD RenderElement *RendererClipChild() const noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGUseElement, SVGGraphicsElement, SVGURIReference>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    void OnInsert() noexcept final;

    void OnPostConnection() noexcept final;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept final;

    void BuildPendingResource() noexcept final;

    void NotifyFinished(CachedResource &resource) noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD RectF GetBBox(StyleUpdateStrategy strategy = AllowStyleUpdate) noexcept final;

    KRYS_NODISCARD Path ToClipPath() noexcept final;

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final;

    // The other file's document, once it's loaded.
    KRYS_NODISCARD Document *ExternalDocument() const noexcept;

    // Starts loading the other file the `href` points into, or stops when it no longer does.
    void UpdateExternalDocument() noexcept;

    // The referenced element, or null when there's none or the reference is in error. Sets @p pendingId to
    // the id to wait for when it's a missing element of this document.
    KRYS_NODISCARD RefPtr<SVGElement> ReferencedElement(DOMStringAtom *pendingId = nullptr) const noexcept;

    // Appends the instances of @p referenced to @p parent.
    void AppendInstances(ContainerNode &parent, SVGElement &referenced) const noexcept;

    // Replaces each `<use>` in the shadow tree with a `<g>` holding its own instances.
    void ExpandUseInstances() const noexcept;

    // Replaces each `<symbol>` in the shadow tree with an `<svg>`.
    void ExpandSymbolInstances() const noexcept;

    // Gives each instance its corresponding element's event listeners.
    void CopyEventListenersToInstances() const noexcept;

    // Gives the instance root, when it's an `<svg>` or `<symbol>`, the width and height of this element, or
    // else its corresponding element's.
    void TransferSizeToInstanceRoot(SVGElement &instanceRoot) const noexcept;

    void ClearShadowTree() noexcept;

    void InvalidateDependentShadowTrees() noexcept;

    KRYS_NODISCARD bool HaveLoadedRequiredResources() noexcept final
    {
      return SVGURIReference::HaveLoadedRequiredResources();
    }

    void SetHaveFiredLoadEvent(bool haveFiredLoadEvent) noexcept final
    {
      _haveFiredLoadEvent = haveFiredLoadEvent;
    }

    KRYS_NODISCARD bool HaveFiredLoadEvent() const noexcept final
    {
      return _haveFiredLoadEvent;
    }

    void SetErrorOccurred(bool errorOccurred) noexcept final
    {
      _errorOccurred = errorOccurred;
    }

    KRYS_NODISCARD bool ErrorOccurred() const noexcept final
    {
      return _errorOccurred;
    }

    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGUseElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGUseElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
