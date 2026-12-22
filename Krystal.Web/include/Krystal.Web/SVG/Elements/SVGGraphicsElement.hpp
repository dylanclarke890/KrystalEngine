#pragma once

#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGTests.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"

namespace krys::web
{
  class SVGMatrix;
  class SVGRect;

  /// @brief An element whose purpose is to render graphics: it has a transform, a bounding box, and takes
  /// part in conditional processing.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGGraphicsElement
  class SVGGraphicsElement : public SVGElement, public SVGTests
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGGraphicsElement);

  private:
    Ref<SVGAnimatedTransformList> _transform;

    // The transform `<animateMotion>` adds after the element's own.
    UniquePtr<AffineTransform> _supplementalTransform;

    // Whether the element's blending is isolated, as masking asks for.
    bool _shouldIsolateBlending {false};

  public:
    /// @brief Whether a query brings the style and layout up to date first.
    enum StyleUpdateStrategy : uint8
    {
      AllowStyleUpdate,
      DisallowStyleUpdate,
    };

    ~SVGGraphicsElement() noexcept override;

#pragma region SVGGraphicsElement

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGraphicsElement__transform
    KRYS_NODISCARD SVGAnimatedTransformList &TransformAnimated() noexcept
    {
      return *_transform;
    }

    /// @brief The element's object bounding box, in its user space.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGraphicsElement__getBBox
    KRYS_NODISCARD Ref<SVGRect> GetBBoxForBindings() noexcept;

    /// @brief The transform from the element's user space to its viewport's, or null if the element isn't
    /// connected.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGraphicsElement__getCTM
    KRYS_NODISCARD RefPtr<SVGMatrix> GetCTMForBindings() noexcept;

    /// @brief The transform from the element's user space to the document's viewport, or null if the element
    /// isn't connected.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGraphicsElement__getScreenCTM
    KRYS_NODISCARD RefPtr<SVGMatrix> GetScreenCTMForBindings() noexcept;

#pragma endregion

    KRYS_NODISCARD const SVGTransformList &Transform() const noexcept
    {
      return _transform->CurrentValue();
    }

    /// @brief The element's object bounding box, after updating layout if @p styleUpdateStrategy allows.
    KRYS_NODISCARD virtual RectF GetBBox(StyleUpdateStrategy styleUpdateStrategy = AllowStyleUpdate) noexcept;

    /// @brief The transform from the element's user space to its viewport's (`getCTM`).
    KRYS_NODISCARD AffineTransform
      GetCTM(StyleUpdateStrategy styleUpdateStrategy = AllowStyleUpdate) noexcept;

    /// @brief The transform from the element's user space to the document's viewport (`getScreenCTM`).
    KRYS_NODISCARD AffineTransform
      GetScreenCTM(StyleUpdateStrategy styleUpdateStrategy = AllowStyleUpdate) noexcept;

    KRYS_NODISCARD AffineTransform LocalCoordinateSpaceTransform(svg::TransformScope) const noexcept override
    {
      return AnimatedLocalTransform();
    }

    /// @brief The element's transform: its `transform` property, or else its `transform` attribute, about its
    /// transform origin, then any from `<animateMotion>`.
    KRYS_NODISCARD virtual AffineTransform AnimatedLocalTransform() const noexcept;

    /// @brief The same, with @p style and in the reference box of @p data.
    KRYS_NODISCARD AffineTransform AnimatedLocalTransform(const css::ComputedStyle &style,
                                                          const TransformOperationData &data) const noexcept;

    KRYS_NODISCARD AffineTransform *EnsureSupplementalTransform() noexcept override;

    KRYS_NODISCARD AffineTransform *SupplementalTransform() const noexcept override
    {
      return _supplementalTransform.get();
    }

    /// @brief Whether the element has a transform of its own, from its attributes or `<animateMotion>`.
    KRYS_NODISCARD virtual bool HasTransformRelatedAttributes() const noexcept
    {
      return !Transform().Concatenate().IsIdentity() || _supplementalTransform;
    }

    KRYS_NODISCARD bool ShouldIsolateBlending() const noexcept
    {
      return _shouldIsolateBlending;
    }

    void SetShouldIsolateBlending(bool isolate) noexcept
    {
      _shouldIsolateBlending = isolate;
    }

    /// @brief The element's equivalent path in its parent's user space, for clipping.
    KRYS_NODISCARD virtual Path ToClipPath() noexcept;

    KRYS_NODISCARD RenderPtr<RenderElement>
      CreateElementRenderer(css::ComputedStyle &&style) noexcept override;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGGraphicsElement, SVGElement, SVGTests>;

  protected:
    SVGGraphicsElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                       svg::ElementInterface interface, svg::ElementFlags flags = {},
                       dom::NodeFlags nodeFlags = {}) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

  private:
    KRYS_NODISCARD AffineTransform ComputeTransform(svg::TransformScope scope,
                                                    StyleUpdateStrategy styleUpdateStrategy) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGGraphicsElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGGraphicsElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
