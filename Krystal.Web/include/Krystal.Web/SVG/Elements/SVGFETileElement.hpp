#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief The `<feTile>` element: its subregion, tiled with its input's.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFETileElement
  class SVGFETileElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFETileElement);

  private:
    Ref<SVGAnimatedString> _in1;

  public:
    explicit SVGFETileElement(Document &document) noexcept;

#pragma region SVGFETileElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfetileelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFETileElement, SVGFilterPrimitiveStandardAttributes>;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFETileElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFETileElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
