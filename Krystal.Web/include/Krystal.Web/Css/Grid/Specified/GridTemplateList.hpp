#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <line-names> = '[' <custom-ident>* ']'
  // https://drafts.csswg.org/css-grid-2/#typedef-line-names
  struct GridLineNames
  {
    SpaceSeparated<SmallList<CustomIdentifier, 0>> Names;

    KRYS_NODISCARD bool operator==(const GridLineNames &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(GridLineNames, Names);

  using GridRepeatItem = Variant<GridTrackSize, GridLineNames>;

  using GridRepeatCount = Variant<Integer<Positive>, keywords::AutoFill, keywords::AutoFit>;

  // repeat( [ <integer [1,∞]> | auto-fill | auto-fit ] , [ <line-names>? <track-size> ]+ <line-names>? ), or
  // only line names in a subgrid.
  // https://drafts.csswg.org/css-grid-2/#funcdef-repeat
  using GridRepeatFunction =
    FunctionNotation<KeywordId::Repeat,
                     CommaSeparated<Tuple<GridRepeatCount, SpaceSeparated<SmallList<GridRepeatItem, 0>>>>>;

  using GridTrackListItem = Variant<GridTrackSize, GridLineNames, GridRepeatFunction>;

  // <track-list> | <auto-track-list>
  // https://drafts.csswg.org/css-grid-2/#typedef-track-list
  using GridTrackList = SpaceSeparated<SmallList<GridTrackListItem, 0>>;

  /// @brief `subgrid` and its lines' names; without any, it's the keyword alone.
  using GridSubgrid = SpaceSeparated<Tuple<keywords::Subgrid, GridTrackList>>;

  /// @brief `grid-template-columns`' and `grid-template-rows`' value.
  // none | <track-list> | <auto-track-list> | subgrid <line-name-list>?
  // https://drafts.csswg.org/css-grid-2/#propdef-grid-template-columns
  struct GridTemplateList
  {
    Variant<keywords::None, keywords::Subgrid, GridSubgrid, GridTrackList> Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(GridTemplateList, Value)

    KRYS_NODISCARD bool operator==(const GridTemplateList &) const noexcept = default;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::GridLineNames);

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::GridLineNames>
  {
    KRYS_NODISCARD Maybe<specified::GridLineNames> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::GridTemplateList>
  {
    KRYS_NODISCARD Maybe<specified::GridTemplateList> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::GridLineNames>
  {
    void operator()(StringBuilder &builder, const specified::GridLineNames &value) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::GridTemplateList)
