#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

namespace krys::web::svg
{
  // The one instantiation of each SVG animated property type (see SVGAnimatedPropertyImpl.hpp).
  template class svg::SharedPrimitiveProperty<bool>;
  template class svg::SharedPrimitiveProperty<int32>;
  template class svg::SharedPrimitiveProperty<float>;
  template class svg::SharedPrimitiveProperty<DOMString>;
  template class svg::AnimatedPrimitiveProperty<bool>;
  template class svg::AnimatedPrimitiveProperty<int32>;
  template class svg::AnimatedPrimitiveProperty<float>;
  template class svg::AnimatedPrimitiveProperty<DOMString>;
  template class svg::AnimatedValueProperty<SVGAngle>;
  template class svg::AnimatedValueProperty<SVGLength>;
  template class svg::AnimatedValueProperty<SVGRect>;
  template class svg::AnimatedValueProperty<SVGPreserveAspectRatio>;
  template class svg::AnimatedPropertyList<SVGLengthList>;
  template class svg::AnimatedPropertyList<SVGNumberList>;
  template class svg::AnimatedPropertyList<SVGPointList>;
  template class svg::AnimatedPropertyList<SVGTransformList>;
  template class svg::AnimatedPropertyList<svg::PathDataProperty>;
}
