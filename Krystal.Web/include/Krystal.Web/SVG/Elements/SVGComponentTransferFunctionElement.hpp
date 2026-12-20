#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

namespace krys::web
{
  template <>
  struct svg::PropertyTraits<ComponentTransferType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA);
    }

    KRYS_NODISCARD static DOMString ToString(ComponentTransferType value) noexcept
    {
      switch (value)
      {
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_UNKNOWN:  return {};
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_IDENTITY: return u8"identity";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_TABLE:    return u8"table";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_DISCRETE: return u8"discrete";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_LINEAR:   return u8"linear";
        case ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA:    return u8"gamma";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static ComponentTransferType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"identity")
      {
        return ComponentTransferType::FECOMPONENTTRANSFER_TYPE_IDENTITY;
      }
      if (value == u8"table")
      {
        return ComponentTransferType::FECOMPONENTTRANSFER_TYPE_TABLE;
      }
      if (value == u8"discrete")
      {
        return ComponentTransferType::FECOMPONENTTRANSFER_TYPE_DISCRETE;
      }
      if (value == u8"linear")
      {
        return ComponentTransferType::FECOMPONENTTRANSFER_TYPE_LINEAR;
      }
      if (value == u8"gamma")
      {
        return ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA;
      }
      return ComponentTransferType::FECOMPONENTTRANSFER_TYPE_UNKNOWN;
    }
  };

  /// @brief The base of the transfer function elements (`<feFuncR>`, `<feFuncG>`, `<feFuncB>`, `<feFuncA>`):
  /// how their `<feComponentTransfer>` maps one channel.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGComponentTransferFunctionElement
  class SVGComponentTransferFunctionElement : public SVGElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGComponentTransferFunctionElement);

  private:
    Ref<SVGAnimatedEnumeration> _type;
    Ref<SVGAnimatedNumberList> _tableValues;
    Ref<SVGAnimatedNumber> _slope;
    Ref<SVGAnimatedNumber> _intercept;
    Ref<SVGAnimatedNumber> _amplitude;
    Ref<SVGAnimatedNumber> _exponent;
    Ref<SVGAnimatedNumber> _offset;

  public:
    enum : uint16
    {
      SVG_FECOMPONENTTRANSFER_TYPE_UNKNOWN =
        ToUnderlying(ComponentTransferType::FECOMPONENTTRANSFER_TYPE_UNKNOWN),
      SVG_FECOMPONENTTRANSFER_TYPE_IDENTITY =
        ToUnderlying(ComponentTransferType::FECOMPONENTTRANSFER_TYPE_IDENTITY),
      SVG_FECOMPONENTTRANSFER_TYPE_TABLE =
        ToUnderlying(ComponentTransferType::FECOMPONENTTRANSFER_TYPE_TABLE),
      SVG_FECOMPONENTTRANSFER_TYPE_DISCRETE =
        ToUnderlying(ComponentTransferType::FECOMPONENTTRANSFER_TYPE_DISCRETE),
      SVG_FECOMPONENTTRANSFER_TYPE_LINEAR =
        ToUnderlying(ComponentTransferType::FECOMPONENTTRANSFER_TYPE_LINEAR),
      SVG_FECOMPONENTTRANSFER_TYPE_GAMMA =
        ToUnderlying(ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA),
    };

#pragma region SVGComponentTransferFunctionElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgcomponenttransferfunctionelement-type
    KRYS_NODISCARD SVGAnimatedEnumeration &TypeAnimated() noexcept
    {
      return *_type;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgcomponenttransferfunctionelement-tablevalues
    KRYS_NODISCARD SVGAnimatedNumberList &TableValuesAnimated() noexcept
    {
      return *_tableValues;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgcomponenttransferfunctionelement-slope
    KRYS_NODISCARD SVGAnimatedNumber &SlopeAnimated() noexcept
    {
      return *_slope;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgcomponenttransferfunctionelement-intercept
    KRYS_NODISCARD SVGAnimatedNumber &InterceptAnimated() noexcept
    {
      return *_intercept;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgcomponenttransferfunctionelement-amplitude
    KRYS_NODISCARD SVGAnimatedNumber &AmplitudeAnimated() noexcept
    {
      return *_amplitude;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgcomponenttransferfunctionelement-exponent
    KRYS_NODISCARD SVGAnimatedNumber &ExponentAnimated() noexcept
    {
      return *_exponent;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgcomponenttransferfunctionelement-offset
    KRYS_NODISCARD SVGAnimatedNumber &OffsetAnimated() noexcept
    {
      return *_offset;
    }

#pragma endregion

    KRYS_NODISCARD ComponentTransferType GetType() const noexcept
    {
      return _type->CurrentValue<ComponentTransferType>();
    }

    KRYS_NODISCARD const SVGNumberList &TableValues() const noexcept
    {
      return _tableValues->CurrentValue();
    }

    KRYS_NODISCARD float Slope() const noexcept
    {
      return _slope->CurrentValue();
    }

    KRYS_NODISCARD float Intercept() const noexcept
    {
      return _intercept->CurrentValue();
    }

    KRYS_NODISCARD float Amplitude() const noexcept
    {
      return _amplitude->CurrentValue();
    }

    KRYS_NODISCARD float Exponent() const noexcept
    {
      return _exponent->CurrentValue();
    }

    KRYS_NODISCARD float Offset() const noexcept
    {
      return _offset->CurrentValue();
    }

    /// @brief The channel the function maps.
    KRYS_NODISCARD virtual ComponentTransferChannel Channel() const noexcept = 0;

    /// @brief The function, from the attributes.
    KRYS_NODISCARD ComponentTransferFunction TransferFunction() const noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGComponentTransferFunctionElement, SVGElement>;

  protected:
    SVGComponentTransferFunctionElement(Document &document, svg::ElementInterface interface) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    // Its feComponentTransfer reads it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept override
    {
      return false;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGComponentTransferFunctionElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEFuncAElement() || target.IsSVGFEFuncBElement() || target.IsSVGFEFuncGElement()
           || target.IsSVGFEFuncRElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
