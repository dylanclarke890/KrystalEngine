#pragma once

#include "Krystal.Web/Css/Fonts/Specified/Types/AnnotationFunction.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/CharacterVariantFunction.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/OrnamentsFunction.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/StylesetFunction.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/StylisticFunction.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/SwashFunction.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The features of a `font-variant-alternates` other than `normal`.
  struct FontVariantAlternatesFeatures
      : AnyOf<StylisticFunction, keywords::HistoricalForms, StylesetFunction, CharacterVariantFunction,
              SwashFunction, OrnamentsFunction, AnnotationFunction>
  {
    using AnyOf::AnyOf;
  };
}
