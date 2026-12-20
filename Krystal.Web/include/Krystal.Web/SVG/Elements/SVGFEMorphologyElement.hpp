#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  template <>
  struct svg::PropertyTraits<MorphologyOperatorType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(MorphologyOperatorType::Dilate);
    }

    KRYS_NODISCARD static DOMString ToString(MorphologyOperatorType value) noexcept
    {
      switch (value)
      {
        case MorphologyOperatorType::Unknown: return {};
        case MorphologyOperatorType::Erode:   return u8"erode";
        case MorphologyOperatorType::Dilate:  return u8"dilate";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static MorphologyOperatorType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"erode")
      {
        return MorphologyOperatorType::Erode;
      }
      if (value == u8"dilate")
      {
        return MorphologyOperatorType::Dilate;
      }
      return MorphologyOperatorType::Unknown;
    }
  };

  /// @brief The `<feMorphology>` element: its input, thinned or fattened.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEMorphologyElement
  class SVGFEMorphologyElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEMorphologyElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedEnumeration> _operator;
    Ref<SVGAnimatedNumber> _radiusX;
    Ref<SVGAnimatedNumber> _radiusY;

  public:
    enum : uint16
    {
      SVG_MORPHOLOGY_OPERATOR_UNKNOWN = ToUnderlying(MorphologyOperatorType::Unknown),
      SVG_MORPHOLOGY_OPERATOR_ERODE = ToUnderlying(MorphologyOperatorType::Erode),
      SVG_MORPHOLOGY_OPERATOR_DILATE = ToUnderlying(MorphologyOperatorType::Dilate),
    };

    explicit SVGFEMorphologyElement(Document &document) noexcept;

#pragma region SVGFEMorphologyElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfemorphologyelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfemorphologyelement-operator
    KRYS_NODISCARD SVGAnimatedEnumeration &OperatorAnimated() noexcept
    {
      return *_operator;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfemorphologyelement-radiusx
    KRYS_NODISCARD SVGAnimatedNumber &RadiusXAnimated() noexcept
    {
      return *_radiusX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfemorphologyelement-radiusy
    KRYS_NODISCARD SVGAnimatedNumber &RadiusYAnimated() noexcept
    {
      return *_radiusY;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD MorphologyOperatorType Operator() const noexcept
    {
      return _operator->CurrentValue<MorphologyOperatorType>();
    }

    KRYS_NODISCARD float RadiusX() const noexcept
    {
      return _radiusX->CurrentValue();
    }

    KRYS_NODISCARD float RadiusY() const noexcept
    {
      return _radiusY->CurrentValue();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEMorphologyElement, SVGFilterPrimitiveStandardAttributes>;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEMorphologyElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEMorphologyElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
