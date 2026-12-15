#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Motion/Specified/Types/OffsetPathAndBox.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'offset-path'> = none | <offset-path> || <coord-box>
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-path
  struct OffsetPath : OneOf<keywords::None, OffsetPathAndBox>
  {
    using PathAndBox = OffsetPathAndBox;

    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OffsetPath>
  {
    KRYS_NODISCARD Maybe<specified::OffsetPath> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}
