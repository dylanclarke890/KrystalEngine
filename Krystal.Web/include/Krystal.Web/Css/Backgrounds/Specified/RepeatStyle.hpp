#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <repetition> = repeat | space | round | no-repeat
  // https://drafts.csswg.org/css-backgrounds-4/#typedef-repetition
  struct Repetition : OneOf<keywords::Repeat, keywords::Space, keywords::Round, keywords::NoRepeat>
  {
    using OneOf::OneOf;
  };

  // <repeat-style> = repeat-x | repeat-y | <repetition>{1,2}
  // https://drafts.csswg.org/css-backgrounds/#typedef-repeat-style
  /// @brief Held as a repetition per axis: `repeat-x` is `repeat no-repeat` and `repeat-y` is `no-repeat
  /// repeat`, and they serialise as the keywords again.
  struct RepeatStyle
  {
    SpaceSeparated<Coalescing<XAndY<Repetition>>> Values;

    KRYS_NODISCARD const Repetition &X() const noexcept
    {
      return Values->x();
    }

    KRYS_NODISCARD const Repetition &Y() const noexcept
    {
      return Values->y();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (X() == Y())
      {
        return visitor(X());
      }
      if (X() == Repetition {keywords::Repeat {}} && Y() == Repetition {keywords::NoRepeat {}})
      {
        return visitor(keywords::RepeatX {});
      }
      if (X() == Repetition {keywords::NoRepeat {}} && Y() == Repetition {keywords::Repeat {}})
      {
        return visitor(keywords::RepeatY {});
      }
      return visitor(Values);
    }

    KRYS_NODISCARD bool operator==(const RepeatStyle &) const noexcept = default;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::RepeatStyle> = true;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::RepeatStyle>
  {
    KRYS_NODISCARD Maybe<specified::RepeatStyle> operator()(TokenRange &, PropertyParserState &,
                                                            const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::RepeatStyle)
