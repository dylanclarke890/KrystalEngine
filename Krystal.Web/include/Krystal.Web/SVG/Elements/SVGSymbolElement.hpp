#pragma once

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"

namespace krys::web
{
  /// @brief The `<symbol>` element: a template of graphics, rendered only where a `<use>` instances it, in a
  /// viewport of its own.
  /// @see https://svgwg.org/svg2-draft/struct.html#InterfaceSVGSymbolElement
  class SVGSymbolElement final : public SVGGraphicsElement, public SVGFitToViewBox
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGSymbolElement);

  public:
    explicit SVGSymbolElement(Document &document) noexcept;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGSymbolElement, SVGGraphicsElement, SVGFitToViewBox>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final;

    // It can be referred to whatever its `display`, which doesn't apply to it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return HasSVGParent();
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGSymbolElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGSymbolElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
