#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridLineName.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <line-names> = '[' <custom-ident>* ']'
  /// @see https://drafts.csswg.org/css-grid-2/#typedef-line-names
  struct GridLineNames
  {
    SpaceSeparated<SmallList<GridLineName, 0>> Names;

    KRYS_NODISCARD bool operator==(const GridLineNames &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::GridLineNames>
  {
    KRYS_NODISCARD Maybe<specified::GridLineNames> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::GridLineNames>
  {
    void operator()(StringBuilder &builder, const specified::GridLineNames &value) noexcept;
  };

  template <>
  struct Shape<specified::GridLineNames> : TupleShape<&specified::GridLineNames::Names>
  {
  };
}
