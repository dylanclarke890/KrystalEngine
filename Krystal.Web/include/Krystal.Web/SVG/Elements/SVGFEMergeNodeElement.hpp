#pragma once

#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/SVGAnimatedString.hpp"

namespace krys::web
{
  /// @brief The `<feMergeNode>` element: one of its `<feMerge>`'s inputs.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEMergeNodeElement
  class SVGFEMergeNodeElement final : public SVGElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEMergeNodeElement);

  private:
    Ref<SVGAnimatedString> _in1;

  public:
    explicit SVGFEMergeNodeElement(Document &document) noexcept;

#pragma region SVGFEMergeNodeElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfemergenodeelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGFEMergeNodeElement, SVGElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    // Its feMerge reads it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return false;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEMergeNodeElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEMergeNodeElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
