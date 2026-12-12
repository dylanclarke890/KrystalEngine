#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Align/Generic/LegacyPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionWithOverflow.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief Serialises `legacy` first.
  // legacy | legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
  struct LegacyAlignment
  {
    keywords::Legacy Legacy;
    Maybe<LegacyPosition> Position;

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

  /// @brief The `justify-self` of a box's children that don't set their own.
  // <'justify-items'> = normal | stretch | <baseline-position>
  //                     | <overflow-position>? [ <self-position> | left | right ]
  //                     | legacy | legacy && [ left | right | center ]
  // https://drafts.csswg.org/css-align/#propdef-justify-items
  struct JustifyItems
  {
    // The legacy alignment is before the position, as `center legacy` starts with one.
    Variant<keywords::Normal, keywords::Stretch, BaselinePosition, LegacyAlignment,
            PositionWithOverflow<SelfPositionOrLeftRight>>
      Value;

    KRYS_NODISCARD bool operator==(const JustifyItems &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(JustifyItems, Value);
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

  template <>
  struct Parse<specified::JustifyItems> : ParseParts<specified::JustifyItems>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::LegacyAlignment, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::JustifyItems);
