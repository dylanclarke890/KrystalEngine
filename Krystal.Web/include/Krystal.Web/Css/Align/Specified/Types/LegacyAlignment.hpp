#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/LegacyPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <cstddef>

namespace krys::web::css::specified
{
  /// @brief `justify-items` with the position its descendants inherit. Serialises `legacy` first.
  // legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
  struct LegacyAlignment
  {
    keywords::Legacy Legacy;
    LegacyPosition Position;

    KRYS_NODISCARD bool operator==(const LegacyAlignment &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const LegacyAlignment &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Legacy;
    }
    else if constexpr (I == 1)
    {
      return value.Position;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::LegacyAlignment>
  {
    KRYS_NODISCARD Maybe<specified::LegacyAlignment> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::LegacyAlignment> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::LegacyAlignment, 2)
