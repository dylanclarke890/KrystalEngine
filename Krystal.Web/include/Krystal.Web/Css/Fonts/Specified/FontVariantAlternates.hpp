#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"

namespace krys::web::css::specified
{
  struct StylisticFunction : Function<keywords::Stylistic, CustomIdentifier>
  {
  };

  struct StylesetFunction : Function<keywords::Styleset, CommaSeparated<SmallList<CustomIdentifier, 0>>>
  {
  };

  struct CharacterVariantFunction
      : Function<keywords::CharacterVariant, CommaSeparated<SmallList<CustomIdentifier, 0>>>
  {
  };

  struct SwashFunction : Function<keywords::Swash, CustomIdentifier>
  {
  };

  struct OrnamentsFunction : Function<keywords::Ornaments, CustomIdentifier>
  {
  };

  struct AnnotationFunction : Function<keywords::Annotation, CustomIdentifier>
  {
  };

  /// @brief The features of a `font-variant-alternates` other than `normal`.
  struct FontVariantAlternatesFeatures
      : AnyOf<StylisticFunction, keywords::HistoricalForms, StylesetFunction, CharacterVariantFunction,
              SwashFunction, OrnamentsFunction, AnnotationFunction>
  {
    using AnyOf::AnyOf;
  };

  // <'font-variant-alternates'> = normal | [ stylistic(<feature-value-name>) || historical-forms ||
  //                               styleset(<feature-value-name>#) || character-variant(<feature-value-name>#)
  //                               || swash(<feature-value-name>) || ornaments(<feature-value-name>) ||
  //                               annotation(<feature-value-name>) ]
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-alternates
  struct FontVariantAlternates : OneOf<keywords::Normal, FontVariantAlternatesFeatures>
  {
    using OneOf::OneOf;
  };
}
