#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Content/Specified/Types/ContentList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'content'> = normal | none | [ <content-replacement> | <content-list> ] [ / <alt-text> ]?
  /// @grammar <content-replacement> = <image>
  /// @see https://drafts.csswg.org/css-content-3/#propdef-content
  // FIXME: Support css-content-3's string-set, bookmark-level, bookmark-label and bookmark-state.
  struct Content : OneOf<keywords::Normal, keywords::None, ContentList>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Content>
  {
    KRYS_NODISCARD Maybe<specified::Content> operator()(TokenRange &, PropertyParserState &,
                                                        const NumberParsingOptions &) noexcept;
  };
}
