#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-view-timeline-inset> = [ auto | <length-percentage> ]{1,2}
  /// @see https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-inset
  /// @brief The start inset, and the end inset when it differs (the start's when left out).
  struct SingleViewTimelineInset : Sequence<Variant<keywords::Auto, LengthPercentage<>>,
                                            Maybe<Variant<keywords::Auto, LengthPercentage<>>>>
  {
    using Inset = Variant<keywords::Auto, LengthPercentage<>>;

    using Sequence::Sequence;

    KRYS_NODISCARD const Inset &Start() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<Inset> &End() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleViewTimelineInset>
  {
    KRYS_NODISCARD Maybe<specified::SingleViewTimelineInset>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}
