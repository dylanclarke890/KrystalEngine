#pragma once

#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGTests.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web
{
  /// @brief The `<mask>` element: graphics whose luminance or alpha masks the elements that reference it.
  /// @note It includes SVGTests, as in Chrome, for its conditional processing attributes, which css-masking's
  /// interface leaves out (see DIFFERENCES.md).
  /// @see https://drafts.csswg.org/css-masking-1/#InterfaceSVGMaskElement
  class SVGMaskElement final : public SVGElement, public SVGTests
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGMaskElement);

  private:
    Ref<SVGAnimatedEnumeration> _maskUnits;
    Ref<SVGAnimatedEnumeration> _maskContentUnits;
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;

  public:
    explicit SVGMaskElement(Document &document) noexcept;

#pragma region SVGMaskElement

    /// @see https://drafts.csswg.org/css-masking-1/#dom-svgmaskelement-maskunits
    KRYS_NODISCARD SVGAnimatedEnumeration &MaskUnitsAnimated() noexcept
    {
      return *_maskUnits;
    }

    /// @see https://drafts.csswg.org/css-masking-1/#dom-svgmaskelement-maskcontentunits
    KRYS_NODISCARD SVGAnimatedEnumeration &MaskContentUnitsAnimated() noexcept
    {
      return *_maskContentUnits;
    }

    /// @see https://drafts.csswg.org/css-masking-1/#dom-svgmaskelement-x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://drafts.csswg.org/css-masking-1/#dom-svgmaskelement-y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://drafts.csswg.org/css-masking-1/#dom-svgmaskelement-width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://drafts.csswg.org/css-masking-1/#dom-svgmaskelement-height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

#pragma endregion

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType MaskUnits() const noexcept
    {
      return _maskUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType MaskContentUnits() const noexcept
    {
      return _maskContentUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    KRYS_NODISCARD const svg::Length &X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    /// @brief The width of the mask's region; zero or negative, nothing is masked in.
    KRYS_NODISCARD const svg::Length &Width() const noexcept
    {
      return _width->CurrentValue();
    }

    /// @brief The height of the mask's region; zero or negative, nothing is masked in.
    KRYS_NODISCARD const svg::Length &Height() const noexcept
    {
      return _height->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGMaskElement, SVGElement, SVGTests>;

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

    // A mask that doesn't exist yet masks nothing.
    KRYS_NODISCARD bool NeedsPendingResourceHandling() const noexcept final
    {
      return false;
    }

    // The region's lengths can be relative to the viewport.
    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGMaskElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGMaskElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
