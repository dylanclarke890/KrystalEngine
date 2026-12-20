#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

namespace krys::web
{
  /// @brief The base of the light source elements (`<feDistantLight>`, `<fePointLight>`, `<feSpotLight>`),
  /// which light their parent `<feDiffuseLighting>` or `<feSpecularLighting>`.
  /// @note Not a spec interface; Chrome has the same base.
  class SVGFELightElement : public SVGElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFELightElement);

  public:
    /// @brief The light, from the attributes.
    KRYS_NODISCARD virtual FilterLightSource Light() const noexcept = 0;

    /// @brief The light source a lighting primitive uses: its first light source child.
    KRYS_NODISCARD static SVGFELightElement *FindLightElement(const SVGElement &lightingElement) noexcept;

  protected:
    SVGFELightElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                      svg::ElementInterface interface) noexcept;

    /// @brief Rebuilds the parent's primitive after one of the light's attributes changes.
    void LightAttributeChanged(const QualifiedName &attributeName) noexcept;

    // Its lighting primitive reads it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return false;
    }

  private:
    void OnChildrenChanged() noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFELightElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEDistantLightElement() || target.IsSVGFEPointLightElement()
           || target.IsSVGFESpotLightElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
