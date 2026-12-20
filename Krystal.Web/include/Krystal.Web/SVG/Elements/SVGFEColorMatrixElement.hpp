#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  template <>
  struct svg::PropertyTraits<ColorMatrixType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA);
    }

    KRYS_NODISCARD static DOMString ToString(ColorMatrixType value) noexcept
    {
      switch (value)
      {
        case ColorMatrixType::FECOLORMATRIX_TYPE_UNKNOWN:          return {};
        case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:           return u8"matrix";
        case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:         return u8"saturate";
        case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE:        return u8"hueRotate";
        case ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA: return u8"luminanceToAlpha";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static ColorMatrixType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"matrix")
      {
        return ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX;
      }
      if (value == u8"saturate")
      {
        return ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE;
      }
      if (value == u8"hueRotate")
      {
        return ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE;
      }
      if (value == u8"luminanceToAlpha")
      {
        return ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA;
      }
      return ColorMatrixType::FECOLORMATRIX_TYPE_UNKNOWN;
    }
  };

  /// @brief The `<feColorMatrix>` element: its input's colours, transformed by a matrix.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEColorMatrixElement
  class SVGFEColorMatrixElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEColorMatrixElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedEnumeration> _type;
    Ref<SVGAnimatedNumberList> _values;

  public:
    enum : uint16
    {
      SVG_FECOLORMATRIX_TYPE_UNKNOWN = ToUnderlying(ColorMatrixType::FECOLORMATRIX_TYPE_UNKNOWN),
      SVG_FECOLORMATRIX_TYPE_MATRIX = ToUnderlying(ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX),
      SVG_FECOLORMATRIX_TYPE_SATURATE = ToUnderlying(ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE),
      SVG_FECOLORMATRIX_TYPE_HUEROTATE = ToUnderlying(ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE),
      SVG_FECOLORMATRIX_TYPE_LUMINANCETOALPHA =
        ToUnderlying(ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA),
    };

    explicit SVGFEColorMatrixElement(Document &document) noexcept;

#pragma region SVGFEColorMatrixElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecolormatrixelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecolormatrixelement-type
    KRYS_NODISCARD SVGAnimatedEnumeration &TypeAnimated() noexcept
    {
      return *_type;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfecolormatrixelement-values
    KRYS_NODISCARD SVGAnimatedNumberList &ValuesAnimated() noexcept
    {
      return *_values;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD ColorMatrixType GetType() const noexcept
    {
      return _type->CurrentValue<ColorMatrixType>();
    }

    KRYS_NODISCARD List<float> Values() const noexcept
    {
      return _values->CurrentValue();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEColorMatrixElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    // Whether `values` has the wrong number of entries for the type: 20 for a matrix, one for saturate and
    // hueRotate.
    KRYS_NODISCARD bool HasWrongNumberOfValues() const noexcept;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEColorMatrixElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEColorMatrixElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
