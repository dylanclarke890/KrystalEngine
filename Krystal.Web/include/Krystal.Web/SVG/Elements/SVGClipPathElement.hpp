#pragma once

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web
{
  /// @brief The `<clipPath>` element: the shapes that clip the elements that reference it.
  /// @note It's a graphics element, as in Chrome, for its `transform` and conditional processing attributes,
  /// where css-masking's interface derives from SVGElement and adds `transform` (see DIFFERENCES.md).
  /// @see https://drafts.csswg.org/css-masking-1/#InterfaceSVGClipPathElement
  class SVGClipPathElement final : public SVGGraphicsElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGClipPathElement);

  private:
    Ref<SVGAnimatedEnumeration> _clipPathUnits;

  public:
    explicit SVGClipPathElement(Document &document) noexcept;

#pragma region SVGClipPathElement

    /// @see https://drafts.csswg.org/css-masking-1/#dom-svgclippathelement-clippathunits
    KRYS_NODISCARD SVGAnimatedEnumeration &ClipPathUnitsAnimated() noexcept
    {
      return *_clipPathUnits;
    }

#pragma endregion

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType ClipPathUnits() const noexcept
    {
      return _clipPathUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGClipPathElement, SVGGraphicsElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    void OnChildrenChanged() noexcept final;

    // It can be referred to whatever its `display`, which doesn't apply to it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return HasSVGParent();
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }

    // A clip path that doesn't exist yet clips nothing.
    KRYS_NODISCARD bool NeedsPendingResourceHandling() const noexcept final
    {
      return false;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGClipPathElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGClipPathElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
