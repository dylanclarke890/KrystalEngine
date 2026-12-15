#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Backgrounds/Specified/Types/Repetition.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Pair.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"
#include <utility>

namespace krys::web::css::specified
{
  /// @brief Held as a repetition per axis: `repeat-x` is `repeat no-repeat` and `repeat-y` is `no-repeat
  /// repeat`, and they serialise as the keywords again.
  /// @grammar <repeat-style> = repeat-x | repeat-y | <repetition>{1,2}
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-repeat-style
  // FIXME: css-backgrounds-4 adds repeat-block and repeat-inline, and makes background-repeat a shorthand of
  // the background-repeat-x, -y, -block and -inline longhands (each <repetition>#).
  struct RepeatStyle
  {
    SpaceSeparated<Coalescing<Pair<Repetition>>> Values;

    KRYS_NODISCARD const Repetition &X() const noexcept
    {
      return Values->First();
    }

    KRYS_NODISCARD const Repetition &Y() const noexcept
    {
      return Values->Second();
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

namespace krys::web::css::traits
{
  /// @brief As the keyword or the repetitions it's visited as.
  template <>
  struct Shape<specified::RepeatStyle> : VariantShape
  {
  };

  template <>
  struct Parse<specified::RepeatStyle>
  {
    KRYS_NODISCARD Maybe<specified::RepeatStyle> operator()(TokenRange &, PropertyParserState &,
                                                            const NumberParsingOptions &) noexcept;
  };
}
