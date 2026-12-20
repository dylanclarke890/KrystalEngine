#pragma once

#include "Krystal.Web/SVG/Animation/AttributeAnimationElement.hpp"

namespace krys::web
{
  /// @brief The `<set>` element: sets an attribute or property to a value for its interval.
  /// @note `SVGAnimateElement` implements a superset of the functionality.
  /// @see https://svgwg.org/specs/animations/#SetElement
  class SVGSetElement final : public svg::AttributeAnimationElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGSetElement);

  public:
    explicit SVGSetElement(Document &document) noexcept
        : svg::AttributeAnimationElement(document, svg::ElementInterface::Set)
    {
      SetAnimationMode(svg::AnimationMode::To);
    }

  private:
    void UpdateAnimationMode() noexcept override
    {
      // No-op, as <set> has a constant animation mode of AnimationMode::To.
      // See: http://www.w3.org/TR/SVG/single-page.html#animate-SetElement
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGSetElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.Interface() == krys::web::svg::ElementInterface::Set;
  }
  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
