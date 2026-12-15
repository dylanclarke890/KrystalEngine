#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/UI/Specified/Types/CursorImage.hpp"
#include "Krystal.Web/Css/UI/Specified/Types/CursorPredefined.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'cursor'> = <cursor-image>#? <cursor-predefined>
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-cursor
  struct Cursor
  {
    CommaSeparated<SmallList<CursorImage, 0>> Images;
    CursorPredefined Predefined;

    /// @brief The keyword, when there are no images.
    KRYS_NODISCARD Maybe<CursorPredefined> Keyword() const noexcept
    {
      return Images.empty() ? Maybe<CursorPredefined> {Predefined} : null;
    }

    KRYS_NODISCARD bool operator==(const Cursor &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Cursor>
  {
    KRYS_NODISCARD Maybe<specified::Cursor> operator()(TokenRange &, PropertyParserState &,
                                                       const NumberParsingOptions &) noexcept;
  };

  /// @brief Each image followed by a comma, then the keyword.
  template <>
  struct Serialise<specified::Cursor>
  {
    void operator()(StringBuilder &builder, const specified::Cursor &value) noexcept;
  };

  template <>
  struct Shape<specified::Cursor> : TupleShape<&specified::Cursor::Images, &specified::Cursor::Predefined>
  {
  };
}
