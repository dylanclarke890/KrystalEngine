#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief An `edgeMode` (feConvolveMatrix's and feGaussianBlur's).
  /// @note FIXME: `mirror` isn't supported; it's taken as an invalid value.
  template <>
  struct svg::PropertyTraits<EdgeModeType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(EdgeModeType::None);
    }

    KRYS_NODISCARD static EdgeModeType InitialValue() noexcept
    {
      return EdgeModeType::None;
    }

    KRYS_NODISCARD static DOMString ToString(EdgeModeType value) noexcept
    {
      switch (value)
      {
        case EdgeModeType::Unknown:   return {};
        case EdgeModeType::Duplicate: return u8"duplicate";
        case EdgeModeType::Wrap:      return u8"wrap";
        case EdgeModeType::None:      return u8"none";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static EdgeModeType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"duplicate")
      {
        return EdgeModeType::Duplicate;
      }
      if (value == u8"wrap")
      {
        return EdgeModeType::Wrap;
      }
      if (value == u8"none")
      {
        return EdgeModeType::None;
      }
      return EdgeModeType::Unknown;
    }
  };

  /// @brief The `<feConvolveMatrix>` element: its input convolved with a kernel.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEConvolveMatrixElement
  class SVGFEConvolveMatrixElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEConvolveMatrixElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedInteger> _orderX;
    Ref<SVGAnimatedInteger> _orderY;
    Ref<SVGAnimatedNumberList> _kernelMatrix;
    Ref<SVGAnimatedNumber> _divisor;
    Ref<SVGAnimatedNumber> _bias;
    Ref<SVGAnimatedInteger> _targetX;
    Ref<SVGAnimatedInteger> _targetY;
    Ref<SVGAnimatedEnumeration> _edgeMode;
    Ref<SVGAnimatedNumber> _kernelUnitLengthX;
    Ref<SVGAnimatedNumber> _kernelUnitLengthY;
    Ref<SVGAnimatedBoolean> _preserveAlpha;

  public:
    enum : uint16
    {
      SVG_EDGEMODE_UNKNOWN = ToUnderlying(EdgeModeType::Unknown),
      SVG_EDGEMODE_DUPLICATE = ToUnderlying(EdgeModeType::Duplicate),
      SVG_EDGEMODE_WRAP = ToUnderlying(EdgeModeType::Wrap),
      SVG_EDGEMODE_NONE = ToUnderlying(EdgeModeType::None),
    };

    explicit SVGFEConvolveMatrixElement(Document &document) noexcept;

#pragma region SVGFEConvolveMatrixElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-orderx
    KRYS_NODISCARD SVGAnimatedInteger &OrderXAnimated() noexcept
    {
      return *_orderX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-ordery
    KRYS_NODISCARD SVGAnimatedInteger &OrderYAnimated() noexcept
    {
      return *_orderY;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-kernelmatrix
    KRYS_NODISCARD SVGAnimatedNumberList &KernelMatrixAnimated() noexcept
    {
      return *_kernelMatrix;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-divisor
    KRYS_NODISCARD SVGAnimatedNumber &DivisorAnimated() noexcept
    {
      return *_divisor;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-bias
    KRYS_NODISCARD SVGAnimatedNumber &BiasAnimated() noexcept
    {
      return *_bias;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-targetx
    KRYS_NODISCARD SVGAnimatedInteger &TargetXAnimated() noexcept
    {
      return *_targetX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-targety
    KRYS_NODISCARD SVGAnimatedInteger &TargetYAnimated() noexcept
    {
      return *_targetY;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-edgemode
    KRYS_NODISCARD SVGAnimatedEnumeration &EdgeModeAnimated() noexcept
    {
      return *_edgeMode;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-kernelunitlengthx
    KRYS_NODISCARD SVGAnimatedNumber &KernelUnitLengthXAnimated() noexcept
    {
      return *_kernelUnitLengthX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-kernelunitlengthy
    KRYS_NODISCARD SVGAnimatedNumber &KernelUnitLengthYAnimated() noexcept
    {
      return *_kernelUnitLengthY;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeconvolvematrixelement-preservealpha
    KRYS_NODISCARD SVGAnimatedBoolean &PreserveAlphaAnimated() noexcept
    {
      return *_preserveAlpha;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD int32 OrderX() const noexcept
    {
      return _orderX->CurrentValue();
    }

    KRYS_NODISCARD int32 OrderY() const noexcept
    {
      return _orderY->CurrentValue();
    }

    KRYS_NODISCARD const SVGNumberList &KernelMatrix() const noexcept
    {
      return _kernelMatrix->CurrentValue();
    }

    KRYS_NODISCARD float Divisor() const noexcept
    {
      return _divisor->CurrentValue();
    }

    KRYS_NODISCARD float Bias() const noexcept
    {
      return _bias->CurrentValue();
    }

    KRYS_NODISCARD int32 TargetX() const noexcept
    {
      return _targetX->CurrentValue();
    }

    KRYS_NODISCARD int32 TargetY() const noexcept
    {
      return _targetY->CurrentValue();
    }

    KRYS_NODISCARD EdgeModeType EdgeMode() const noexcept
    {
      return _edgeMode->CurrentValue<EdgeModeType>();
    }

    KRYS_NODISCARD float KernelUnitLengthX() const noexcept
    {
      return _kernelUnitLengthX->CurrentValue();
    }

    KRYS_NODISCARD float KernelUnitLengthY() const noexcept
    {
      return _kernelUnitLengthY->CurrentValue();
    }

    KRYS_NODISCARD bool PreserveAlpha() const noexcept
    {
      return _preserveAlpha->CurrentValue();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEConvolveMatrixElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1())};
    }

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEConvolveMatrixElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEConvolveMatrixElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
