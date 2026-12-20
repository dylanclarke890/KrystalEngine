#pragma once

#include "Krystal.Web/SVG/Elements/SVGFELightElement.hpp"

namespace krys::web
{
  /// @brief The `<fePointLight>` element: a light source at a point.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEPointLightElement
  class SVGFEPointLightElement final : public SVGFELightElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEPointLightElement);

  private:
    Ref<SVGAnimatedNumber> _x;
    Ref<SVGAnimatedNumber> _y;
    Ref<SVGAnimatedNumber> _z;

  public:
    explicit SVGFEPointLightElement(Document &document) noexcept;

#pragma region SVGFEPointLightElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfepointlightelement-x
    KRYS_NODISCARD SVGAnimatedNumber &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfepointlightelement-y
    KRYS_NODISCARD SVGAnimatedNumber &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfepointlightelement-z
    KRYS_NODISCARD SVGAnimatedNumber &ZAnimated() noexcept
    {
      return *_z;
    }

#pragma endregion

    KRYS_NODISCARD float X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD float Y() const noexcept
    {
      return _y->CurrentValue();
    }

    KRYS_NODISCARD float Z() const noexcept
    {
      return _z->CurrentValue();
    }

    KRYS_NODISCARD FilterLightSource Light() const noexcept final;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGFEPointLightElement, SVGElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEPointLightElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEPointLightElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
