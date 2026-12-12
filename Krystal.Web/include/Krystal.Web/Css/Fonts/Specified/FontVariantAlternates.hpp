#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  using StylisticFunction = FunctionNotation<KeywordId::Stylistic, CustomIdentifier>;

  using StylesetFunction =
    FunctionNotation<KeywordId::Styleset, CommaSeparated<SmallList<CustomIdentifier, 0>>>;

  using CharacterVariantFunction =
    FunctionNotation<KeywordId::CharacterVariant, CommaSeparated<SmallList<CustomIdentifier, 0>>>;

  using SwashFunction = FunctionNotation<KeywordId::Swash, CustomIdentifier>;

  using OrnamentsFunction = FunctionNotation<KeywordId::Ornaments, CustomIdentifier>;

  using AnnotationFunction = FunctionNotation<KeywordId::Annotation, CustomIdentifier>;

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
  using FontVariantAlternates = Variant<keywords::Normal, FontVariantAlternatesFeatures>;
}
