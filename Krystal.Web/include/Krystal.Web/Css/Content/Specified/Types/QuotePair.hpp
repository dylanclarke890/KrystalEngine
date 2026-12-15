#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  /// @brief `<string> <string>`: a level's quotes.
  struct QuotePair : Pair<CSSOMString>
  {
    using Pair::Pair;

    KRYS_NODISCARD const CSSOMString &Open() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CSSOMString &Close() const noexcept
    {
      return Get<1>();
    }
  };
}
