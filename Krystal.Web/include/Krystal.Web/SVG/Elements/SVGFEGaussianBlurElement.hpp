#pragma once

#include "Krystal.Web/SVG/Elements/SVGFEConvolveMatrixElement.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief The `<feGaussianBlur>` element: its input, blurred.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEGaussianBlurElement
  class SVGFEGaussianBlurElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEGaussianBlurElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedNumber> _stdDeviationX;
    Ref<SVGAnimatedNumber> _stdDeviationY;
    Ref<SVGAnimatedEnumeration> _edgeMode;

  public:
    enum : uint16
    {
      SVG_EDGEMODE_UNKNOWN = ToUnderlying(EdgeModeType::Unknown),
      SVG_EDGEMODE_DUPLICATE = ToUnderlying(EdgeModeType::Duplicate),
      SVG_EDGEMODE_WRAP = ToUnderlying(EdgeModeType::Wrap),
      SVG_EDGEMODE_NONE = ToUnderlying(EdgeModeType::None),
    };

    explicit SVGFEGaussianBlurElement(Document &document) noexcept;

#pragma region SVGFEGaussianBlurElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfegaussianblurelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfegaussianblurelement-stddeviationx
    KRYS_NODISCARD SVGAnimatedNumber &StdDeviationXAnimated() noexcept
    {
      return *_stdDeviationX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfegaussianblurelement-stddeviationy
    KRYS_NODISCARD SVGAnimatedNumber &StdDeviationYAnimated() noexcept
    {
      return *_stdDeviationY;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfegaussianblurelement-edgemode
    KRYS_NODISCARD SVGAnimatedEnumeration &EdgeModeAnimated() noexcept
    {
      return *_edgeMode;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfegaussianblurelement-setstddeviation
    void SetStdDeviation(float stdDeviationX, float stdDeviationY) noexcept;

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD float StdDeviationX() const noexcept
    {
      return _stdDeviationX->CurrentValue();
    }

    KRYS_NODISCARD float StdDeviationY() const noexcept
    {
      return _stdDeviationY->CurrentValue();
    }

    KRYS_NODISCARD EdgeModeType EdgeMode() const noexcept
    {
      return _edgeMode->CurrentValue<EdgeModeType>();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEGaussianBlurElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1())};
    }

    KRYS_NODISCARD bool IsIdentity() const noexcept final;

    KRYS_NODISCARD IntOutsets Outsets(const RectF &targetBoundingBox,
                                      SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept final;

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEGaussianBlurElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEGaussianBlurElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
