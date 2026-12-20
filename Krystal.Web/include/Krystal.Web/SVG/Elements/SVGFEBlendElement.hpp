#pragma once

#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief feBlend's `mode`: a `<blend-mode>`, which `BlendMode`'s values from `Normal` (1) to `Luminosity`
  /// (16) number as the SVG_FEBLEND_MODE_* constants do.
  template <>
  struct svg::PropertyTraits<BlendMode>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(BlendMode::Luminosity);
    }

    /// @brief The blend mode @p value names, or 0 (unknown) if it names none of `<blend-mode>`'s.
    KRYS_NODISCARD static BlendMode FromString(SVGElement &, DOMStringView value) noexcept
    {
      auto mode = BlendMode::Normal;
      if (!ParseBlendMode(value, mode) || mode > BlendMode::Luminosity)
      {
        return static_cast<BlendMode>(0);
      }
      return mode;
    }

    KRYS_NODISCARD static DOMString ToString(BlendMode value) noexcept
    {
      if (value > BlendMode::Luminosity)
      {
        return {};
      }
      auto name = BlendModeName(value);
      return DOMString(name.begin(), name.end());
    }
  };

  /// @brief The `<feBlend>` element: its first input blended over its second.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEBlendElement
  class SVGFEBlendElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEBlendElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedString> _in2;
    Ref<SVGAnimatedEnumeration> _mode;

  public:
    enum : uint16
    {
      SVG_FEBLEND_MODE_UNKNOWN = 0,
      SVG_FEBLEND_MODE_NORMAL = ToUnderlying(BlendMode::Normal),
      SVG_FEBLEND_MODE_MULTIPLY = ToUnderlying(BlendMode::Multiply),
      SVG_FEBLEND_MODE_SCREEN = ToUnderlying(BlendMode::Screen),
      SVG_FEBLEND_MODE_DARKEN = ToUnderlying(BlendMode::Darken),
      SVG_FEBLEND_MODE_LIGHTEN = ToUnderlying(BlendMode::Lighten),
      SVG_FEBLEND_MODE_OVERLAY = ToUnderlying(BlendMode::Overlay),
      SVG_FEBLEND_MODE_COLOR_DODGE = ToUnderlying(BlendMode::ColorDodge),
      SVG_FEBLEND_MODE_COLOR_BURN = ToUnderlying(BlendMode::ColorBurn),
      SVG_FEBLEND_MODE_HARD_LIGHT = ToUnderlying(BlendMode::HardLight),
      SVG_FEBLEND_MODE_SOFT_LIGHT = ToUnderlying(BlendMode::SoftLight),
      SVG_FEBLEND_MODE_DIFFERENCE = ToUnderlying(BlendMode::Difference),
      SVG_FEBLEND_MODE_EXCLUSION = ToUnderlying(BlendMode::Exclusion),
      SVG_FEBLEND_MODE_HUE = ToUnderlying(BlendMode::Hue),
      SVG_FEBLEND_MODE_SATURATION = ToUnderlying(BlendMode::Saturation),
      SVG_FEBLEND_MODE_COLOR = ToUnderlying(BlendMode::Color),
      SVG_FEBLEND_MODE_LUMINOSITY = ToUnderlying(BlendMode::Luminosity),
    };

    explicit SVGFEBlendElement(Document &document) noexcept;

#pragma region SVGFEBlendElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeblendelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeblendelement-in2
    KRYS_NODISCARD SVGAnimatedString &In2Animated() noexcept
    {
      return *_in2;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeblendelement-mode
    KRYS_NODISCARD SVGAnimatedEnumeration &ModeAnimated() noexcept
    {
      return *_mode;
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

    KRYS_NODISCARD BlendMode Mode() const noexcept
    {
      return _mode->CurrentValue<BlendMode>();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEBlendElement, SVGFilterPrimitiveStandardAttributes>;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEBlendElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEBlendElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
