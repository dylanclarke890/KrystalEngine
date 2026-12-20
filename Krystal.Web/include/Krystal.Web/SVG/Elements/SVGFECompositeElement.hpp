#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief feComposite's `operator`; `lighter` has no IDL constant, so reads back as unknown.
  template <>
  struct svg::PropertyTraits<CompositeOperationType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC);
    }

    KRYS_NODISCARD static DOMString ToString(CompositeOperationType value) noexcept
    {
      switch (value)
      {
        case CompositeOperationType::FECOMPOSITE_OPERATOR_UNKNOWN:    return {};
        case CompositeOperationType::FECOMPOSITE_OPERATOR_OVER:       return u8"over";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_IN:         return u8"in";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_OUT:        return u8"out";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP:       return u8"atop";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_XOR:        return u8"xor";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC: return u8"arithmetic";
        case CompositeOperationType::FECOMPOSITE_OPERATOR_LIGHTER:    return u8"lighter";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static CompositeOperationType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"over")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_OVER;
      }
      if (value == u8"in")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_IN;
      }
      if (value == u8"out")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_OUT;
      }
      if (value == u8"atop")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP;
      }
      if (value == u8"xor")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_XOR;
      }
      if (value == u8"lighter")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_LIGHTER;
      }
      if (value == u8"arithmetic")
      {
        return CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC;
      }
      return CompositeOperationType::FECOMPOSITE_OPERATOR_UNKNOWN;
    }
  };

  /// @brief The `<feComposite>` element: its two inputs combined by a Porter-Duff operator or arithmetically.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFECompositeElement
  class SVGFECompositeElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFECompositeElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedString> _in2;
    Ref<SVGAnimatedEnumeration> _operator;
    Ref<SVGAnimatedNumber> _k1;
    Ref<SVGAnimatedNumber> _k2;
    Ref<SVGAnimatedNumber> _k3;
    Ref<SVGAnimatedNumber> _k4;

  public:
    enum : uint16
    {
      SVG_FECOMPOSITE_OPERATOR_UNKNOWN = ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_UNKNOWN),
      SVG_FECOMPOSITE_OPERATOR_OVER = ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_OVER),
      SVG_FECOMPOSITE_OPERATOR_IN = ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_IN),
      SVG_FECOMPOSITE_OPERATOR_OUT = ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_OUT),
      SVG_FECOMPOSITE_OPERATOR_ATOP = ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_ATOP),
      SVG_FECOMPOSITE_OPERATOR_XOR = ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_XOR),
      SVG_FECOMPOSITE_OPERATOR_ARITHMETIC =
        ToUnderlying(CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC),
    };

    explicit SVGFECompositeElement(Document &document) noexcept;

#pragma region SVGFECompositeElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecompositeelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecompositeelement-in2
    KRYS_NODISCARD SVGAnimatedString &In2Animated() noexcept
    {
      return *_in2;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecompositeelement-operator
    KRYS_NODISCARD SVGAnimatedEnumeration &OperatorAnimated() noexcept
    {
      return *_operator;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecompositeelement-k1
    KRYS_NODISCARD SVGAnimatedNumber &K1Animated() noexcept
    {
      return *_k1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecompositeelement-k2
    KRYS_NODISCARD SVGAnimatedNumber &K2Animated() noexcept
    {
      return *_k2;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecompositeelement-k3
    KRYS_NODISCARD SVGAnimatedNumber &K3Animated() noexcept
    {
      return *_k3;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecompositeelement-k4
    KRYS_NODISCARD SVGAnimatedNumber &K4Animated() noexcept
    {
      return *_k4;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD DOMString In2() const noexcept
    {
      return _in2->CurrentValue();
    }

    KRYS_NODISCARD CompositeOperationType Operator() const noexcept
    {
      return _operator->CurrentValue<CompositeOperationType>();
    }

    KRYS_NODISCARD float K1() const noexcept
    {
      return _k1->CurrentValue();
    }

    KRYS_NODISCARD float K2() const noexcept
    {
      return _k2->CurrentValue();
    }

    KRYS_NODISCARD float K3() const noexcept
    {
      return _k3->CurrentValue();
    }

    KRYS_NODISCARD float K4() const noexcept
    {
      return _k4->CurrentValue();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFECompositeElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1()), DOMStringAtom(In2())};
    }

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFECompositeElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFECompositeElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
