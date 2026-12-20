#pragma once

#include "Krystal.Web/SVG/Animation/AttributeAnimationElement.hpp"
#include "Krystal.Web/SVG/Transform.hpp"

namespace krys::web
{
  /// @brief The `<animateTransform>` element: animates one type of transform, post-multiplied onto its
  /// target's transform list.
  /// @see https://svgwg.org/specs/animations/#AnimateTransformElement
  class SVGAnimateTransformElement final : public svg::AttributeAnimationElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGAnimateTransformElement);

  private:
    svg::TransformType _type {svg::TransformType::Translate};

  public:
    explicit SVGAnimateTransformElement(Document &document) noexcept;

    /// @brief The `type` of transform animated; unknown (the element is in error) when it isn't one of
    /// `translate`, `scale`, `rotate`, `skewX` and `skewY`.
    /// @see https://svgwg.org/specs/animations/#AnimateTransformElementTypeAttribute
    KRYS_NODISCARD svg::TransformType TransformType() const noexcept
    {
      return _type;
    }

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    KRYS_NODISCARD bool HasValidAttributeType() const noexcept final;

    // A value as the transform function of the type: "10 20" becomes "translate(10 20)".
    KRYS_NODISCARD DOMString AnimateRangeString(DOMStringView string) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGAnimateTransformElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.Interface() == krys::web::svg::ElementInterface::AnimateTransform;
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
