#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"

namespace krys::web::css::specified
{
  /// @brief `<string> <string>`: a level's quotes.
  struct QuotePair : Sequence<CSSOMString, CSSOMString>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const CSSOMString &Open() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CSSOMString &Close() const noexcept
    {
      return Get<1>();
    }
  };

  // <'quotes'> = auto | none | [ <string> <string> ]+
  // https://drafts.csswg.org/css-content-3/#propdef-quotes
  struct Quotes : OneOf<keywords::Auto, keywords::None, SpaceSeparated<SmallList<QuotePair, 0>>>
  {
    using OneOf::OneOf;
  };
}
