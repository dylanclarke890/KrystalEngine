#pragma once

#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

namespace krys::web
{
  /// @brief The `<path>` element: a shape drawn by path data, from the `d` property, which its `d` attribute
  /// is the presentation attribute of.
  /// @see https://svgwg.org/svg2-draft/paths.html#InterfaceSVGPathElement
  class SVGPathElement final : public SVGGeometryElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGPathElement);

  private:
    Ref<svg::AnimatedPathData> _pathData;

  public:
    explicit SVGPathElement(Document &document) noexcept;

    /// @brief The length of the path data, which the element has whether or not it's rendered.
    KRYS_NODISCARD ExceptionOr<float> GetTotalLength() const noexcept final;

    KRYS_NODISCARD ExceptionOr<Ref<SVGPoint>> GetPointAtLength(float distance) const noexcept final;

    KRYS_NODISCARD RectF GetBBox(StyleUpdateStrategy styleUpdateStrategy = AllowStyleUpdate) noexcept final;

    /// @brief The path data the element is drawn with: the `d` property's once it has a renderer, otherwise
    /// the `d` attribute's.
    KRYS_NODISCARD const svg::PathData &PathData() const noexcept;

    /// @brief The element's path, from `PathData`.
    KRYS_NODISCARD Path GetPath() const noexcept;

    /// @brief The path its `d` property gives in @p style.
    KRYS_NODISCARD static Path GetPath(const css::ComputedStyle &style) noexcept;

    /// @brief Tells the `<mpath>` elements that refer to the element that its path changed.
    void PathDidChange() noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGPathElement, SVGGeometryElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD bool SupportsMarkers() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    void OnInsert() noexcept final;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept final;

    void CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                const DOMStringAtom &namespaceURI, DOMStringView value,
                                                css::MutableStyleProperties &style) noexcept final;

    void CollectExtraStyleForPresentationalHints(css::MutableStyleProperties &style) noexcept override;

    /// @brief Adds the `d` attribute's path data to @p style as the `d` property.
    void CollectDPresentationalHint(css::MutableStyleProperties &style) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGPathElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGPathElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
