#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridSubgrid.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridTrackList.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief `grid-template-columns`' and `grid-template-rows`' value.
  // none | <track-list> | <auto-track-list> | subgrid <line-name-list>?
  // FIXME: Take any <track-size> in an <auto-repeat>, as css-grid-3 allows; this wants <fixed-size>s.
  /// @see https://drafts.csswg.org/css-grid-2/#propdef-grid-template-columns
  struct GridTemplateList : OneOf<keywords::None, keywords::Subgrid, GridSubgrid, GridTrackList>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::GridTemplateList>
  {
    KRYS_NODISCARD Maybe<specified::GridTemplateList> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };
}
