#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseAnyOrder.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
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

  /// @brief The alternates to use, each naming its `@font-feature-values`.
  struct FontVariantAlternatesFeatures
  {
    Maybe<StylisticFunction> Stylistic;
    Maybe<keywords::HistoricalForms> HistoricalForms;
    Maybe<StylesetFunction> Styleset;
    Maybe<CharacterVariantFunction> CharacterVariant;
    Maybe<SwashFunction> Swash;
    Maybe<OrnamentsFunction> Ornaments;
    Maybe<AnnotationFunction> Annotation;

    KRYS_NODISCARD bool operator==(const FontVariantAlternatesFeatures &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FontVariantAlternatesFeatures &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Stylistic;
    }
    else if constexpr (I == 1)
    {
      return value.HistoricalForms;
    }
    else if constexpr (I == 2)
    {
      return value.Styleset;
    }
    else if constexpr (I == 3)
    {
      return value.CharacterVariant;
    }
    else if constexpr (I == 4)
    {
      return value.Swash;
    }
    else if constexpr (I == 5)
    {
      return value.Ornaments;
    }
    else if constexpr (I == 6)
    {
      return value.Annotation;
    }
  }

  // <'font-variant-alternates'> = normal | [ stylistic(<feature-value-name>) || historical-forms ||
  //                               styleset(<feature-value-name>#) || character-variant(<feature-value-name>#)
  //                               || swash(<feature-value-name>) || ornaments(<feature-value-name>) ||
  //                               annotation(<feature-value-name>) ]
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-alternates
  using FontVariantAlternates = Variant<keywords::Normal, FontVariantAlternatesFeatures>;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontVariantAlternatesFeatures>
      : ParseAnyOrder<specified::FontVariantAlternatesFeatures>
  {
  };

  template <>
  struct Serialise<specified::FontVariantAlternatesFeatures> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontVariantAlternatesFeatures, 7)
