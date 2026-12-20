#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  template <>
  struct svg::PropertyTraits<ChannelSelectorType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(ChannelSelectorType::CHANNEL_A);
    }

    KRYS_NODISCARD static DOMString ToString(ChannelSelectorType value) noexcept
    {
      switch (value)
      {
        case ChannelSelectorType::CHANNEL_UNKNOWN: return {};
        case ChannelSelectorType::CHANNEL_R:       return u8"R";
        case ChannelSelectorType::CHANNEL_G:       return u8"G";
        case ChannelSelectorType::CHANNEL_B:       return u8"B";
        case ChannelSelectorType::CHANNEL_A:       return u8"A";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static ChannelSelectorType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"R")
      {
        return ChannelSelectorType::CHANNEL_R;
      }
      if (value == u8"G")
      {
        return ChannelSelectorType::CHANNEL_G;
      }
      if (value == u8"B")
      {
        return ChannelSelectorType::CHANNEL_B;
      }
      if (value == u8"A")
      {
        return ChannelSelectorType::CHANNEL_A;
      }
      return ChannelSelectorType::CHANNEL_UNKNOWN;
    }
  };

  /// @brief The `<feDisplacementMap>` element: its first input, displaced by its second's channels.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEDisplacementMapElement
  class SVGFEDisplacementMapElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEDisplacementMapElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedString> _in2;
    Ref<SVGAnimatedNumber> _scale;
    Ref<SVGAnimatedEnumeration> _xChannelSelector;
    Ref<SVGAnimatedEnumeration> _yChannelSelector;

  public:
    enum : uint16
    {
      SVG_CHANNEL_UNKNOWN = ToUnderlying(ChannelSelectorType::CHANNEL_UNKNOWN),
      SVG_CHANNEL_R = ToUnderlying(ChannelSelectorType::CHANNEL_R),
      SVG_CHANNEL_G = ToUnderlying(ChannelSelectorType::CHANNEL_G),
      SVG_CHANNEL_B = ToUnderlying(ChannelSelectorType::CHANNEL_B),
      SVG_CHANNEL_A = ToUnderlying(ChannelSelectorType::CHANNEL_A),
    };

    explicit SVGFEDisplacementMapElement(Document &document) noexcept;

#pragma region SVGFEDisplacementMapElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedisplacementmapelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedisplacementmapelement-in2
    KRYS_NODISCARD SVGAnimatedString &In2Animated() noexcept
    {
      return *_in2;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedisplacementmapelement-scale
    KRYS_NODISCARD SVGAnimatedNumber &ScaleAnimated() noexcept
    {
      return *_scale;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedisplacementmapelement-xchannelselector
    KRYS_NODISCARD SVGAnimatedEnumeration &XChannelSelectorAnimated() noexcept
    {
      return *_xChannelSelector;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedisplacementmapelement-ychannelselector
    KRYS_NODISCARD SVGAnimatedEnumeration &YChannelSelectorAnimated() noexcept
    {
      return *_yChannelSelector;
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

    KRYS_NODISCARD float Scale() const noexcept
    {
      return _scale->CurrentValue();
    }

    KRYS_NODISCARD ChannelSelectorType XChannelSelector() const noexcept
    {
      return _xChannelSelector->CurrentValue<ChannelSelectorType>();
    }

    KRYS_NODISCARD ChannelSelectorType YChannelSelector() const noexcept
    {
      return _yChannelSelector->CurrentValue<ChannelSelectorType>();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEDisplacementMapElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1()), DOMStringAtom(In2())};
    }

    KRYS_NODISCARD IntOutsets Outsets(const RectF &targetBoundingBox,
                                      SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept final;

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEDisplacementMapElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEDisplacementMapElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
