#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'block-step-insert'> = margin-box | padding-box | content-box
  /// @see https://drafts.csswg.org/css-rhythm-1/#propdef-block-step-insert
  struct BlockStepInsert : OneOf<keywords::MarginBox, keywords::PaddingBox, keywords::ContentBox>
  {
    using OneOf::OneOf;
  };
}
