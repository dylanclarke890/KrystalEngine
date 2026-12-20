#include "Krystal.Web/SVG/Elements/SVGAnimateTransformElement.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGAnimateTransformElement::SVGAnimateTransformElement(Document &document) noexcept
      : svg::AttributeAnimationElement(document, svg::ElementInterface::AnimateTransform)
  {
  }

  void SVGAnimateTransformElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                    Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::TypeAttr())
    {
      // The initial value is translate; matrix isn't one of the values.
      if (!value)
      {
        _type = svg::TransformType::Translate;
      }
      else
      {
        auto rest = *value;
        auto type = svg::ParseTransformType(rest);
        _type =
          type && rest.empty() && *type != svg::TransformType::Matrix ? *type : svg::TransformType::Unknown;
      }
    }
    svg::AttributeAnimationElement::AttributeChanged(name, oldValue, value);
  }

  bool SVGAnimateTransformElement::HasValidAttributeType() const noexcept
  {
    // The transform list is an attribute, not a CSS property.
    return TargetElement() && GetAttributeType() != AttributeType::CSS
           && svg::AttributeAnimationElement::HasValidAttributeType();
  }

  DOMString SVGAnimateTransformElement::AnimateRangeString(DOMStringView string) const noexcept
  {
    DOMString function {svg::Transform::FunctionPrefix(_type)};
    function += string;
    function += u8')';
    return function;
  }
}
