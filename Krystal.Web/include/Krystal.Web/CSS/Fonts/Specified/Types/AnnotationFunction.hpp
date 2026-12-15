#pragma once

#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  struct AnnotationFunction : Function<keywords::Annotation, CustomIdentifier>
  {
  };
}
