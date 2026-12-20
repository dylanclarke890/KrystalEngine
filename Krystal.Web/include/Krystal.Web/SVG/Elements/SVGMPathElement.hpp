#pragma once

#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web
{
  class SVGGeometryElement;

  /// @brief The `<mpath>` element: references the `<path>` or shape whose outline its parent
  /// `<animateMotion>` moves along.
  /// @see https://svgwg.org/specs/animations/#MPathElement
  class SVGMPathElement final : public SVGElement, public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGMPathElement);

  public:
    explicit SVGMPathElement(Document &document) noexcept;

    ~SVGMPathElement() noexcept override;

    /// @brief The `<path>` or shape the `href` references; null when it references anything else or nothing.
    /// @see https://svgwg.org/specs/animations/#MPathElementHrefAttribute
    KRYS_NODISCARD RefPtr<SVGGeometryElement> ShapeElement() noexcept;

    /// @brief Has the parent `<animateMotion>` take the referenced path again.
    void TargetPathChanged() noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGMPathElement, SVGElement, SVGURIReference>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    void OnPostConnection() noexcept final;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept final;

    void BuildPendingResource() noexcept final;

    // Its <animateMotion> reads it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return false;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGMPathElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.Interface() == krys::web::svg::ElementInterface::MPath;
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
