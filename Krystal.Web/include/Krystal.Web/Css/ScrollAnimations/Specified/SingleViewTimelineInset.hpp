#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <single-view-timeline-inset> = [ auto | <length-percentage> ]{1,2}
  // https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-inset
  /// @brief The start inset, and the end inset when it differs (the start's when left out).
  struct SingleViewTimelineInset
  {
    using Inset = Variant<keywords::Auto, LengthPercentage<>>;

    Inset Start;
    Maybe<Inset> End;

    KRYS_NODISCARD bool operator==(const SingleViewTimelineInset &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const SingleViewTimelineInset &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Start;
    }
    else if constexpr (I == 1)
    {
      return value.End;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleViewTimelineInset>
  {
    KRYS_NODISCARD Maybe<specified::SingleViewTimelineInset>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::SingleViewTimelineInset> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleViewTimelineInset> = true;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SingleViewTimelineInset, 2)
