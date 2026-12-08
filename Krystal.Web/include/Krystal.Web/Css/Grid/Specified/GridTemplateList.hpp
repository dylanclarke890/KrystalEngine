#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Values/Generic/CommaSeparatedTuple.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Generic/SpaceSeparatedTuple.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  // <line-names> = '[' <custom-ident>* ']'
  // https://drafts.csswg.org/css-grid-2/#typedef-line-names
  struct GridLineNames
  {
    SpaceSeparatedList<CustomIdentifier> Names;

    KRYS_NODISCARD bool operator==(const GridLineNames &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(GridLineNames, Names);

  using GridRepeatItem = Variant<GridTrackSize, GridLineNames>;

  using GridRepeatCount = Variant<Integer<Positive>, keywords::AutoFill, keywords::AutoFit>;

  // repeat( [ <integer [1,∞]> | auto-fill | auto-fit ] , [ <line-names>? <track-size> ]+ <line-names>? ), or
  // only line names in a subgrid.
  // https://drafts.csswg.org/css-grid-2/#funcdef-repeat
  using GridRepeatFunction =
    FunctionNotation<ValueId::Repeat,
                     CommaSeparatedTuple<GridRepeatCount, SpaceSeparatedList<GridRepeatItem>>>;

  using GridTrackListItem = Variant<GridTrackSize, GridLineNames, GridRepeatFunction>;

  // <track-list> | <auto-track-list>
  // https://drafts.csswg.org/css-grid-2/#typedef-track-list
  using GridTrackList = SpaceSeparatedList<GridTrackListItem>;

  /// @brief `subgrid` and its lines' names; without any, it's the keyword alone.
  using GridSubgrid = SpaceSeparatedTuple<keywords::Subgrid, GridTrackList>;

  /// @brief `grid-template-columns`' and `grid-template-rows`' value.
  // none | <track-list> | <auto-track-list> | subgrid <line-name-list>?
  // https://drafts.csswg.org/css-grid-2/#propdef-grid-template-columns
  using GridTemplateList = Variant<keywords::None, keywords::Subgrid, GridSubgrid, GridTrackList>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::GridLineNames);

namespace krys::web::css
{
  template <>
  struct traits::Serialise<specified::GridLineNames>
  {
    void operator()(StringBuilder &builder, const specified::GridLineNames &value) noexcept;
  };
}

namespace krys::web::css
{
  // Instantiated in GridTemplateList.cpp.
  extern template struct SpecifiedType<specified::GridTemplateList>;
}
