#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar filter() = filter( [ <image> | <string> ], <filter-value-list> )
  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter
  /// @brief A `<string>` is held as the `url()` image it names; the filter isn't `none`.
  struct FilterImage
  {
    Image Source;
    Filter Effects;

    KRYS_NODISCARD bool operator==(const FilterImage &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FilterImage>
  {
    KRYS_NODISCARD Maybe<specified::FilterImage> operator()(TokenRange &, PropertyParserState &,
                                                            const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::FilterImage> : SerialiseSeparated<ValueSeparator::Comma>
  {
  };

  template <>
  struct Shape<specified::FilterImage>
      : TupleShape<&specified::FilterImage::Source, &specified::FilterImage::Effects>
  {
  };
}
