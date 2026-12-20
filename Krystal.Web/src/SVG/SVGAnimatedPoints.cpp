#include "Krystal.Web/SVG/SVGAnimatedPoints.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGAnimatedPoints::SVGAnimatedPoints(SVGElement *contextElement) noexcept
      : _points(SVGAnimatedPointList::Create(contextElement))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGAnimatedPoints::_points>(SVGNames::PointsAttr());
    }
  }

  void SVGAnimatedPoints::ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::PointsAttr())
    {
      _points->BaseVal()->Parse(value.value_or(DOMStringView {}));
    }
  }

  bool SVGAnimatedPoints::IsKnownAttribute(const QualifiedName &attributeName) noexcept
  {
    return PropertyRegistry::IsKnownAttribute(attributeName);
  }
}
