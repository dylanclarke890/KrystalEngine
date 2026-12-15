#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Backgrounds/Specified/Types/BackgroundSizeLength.hpp"
#include "Krystal.Web/CSS/Values/Specified/Pair.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The width and the height. A lone width is given an `auto` height, and both are serialised, as
  /// the spec has it.
  /// @grammar [ <length-percentage [0,∞]> | auto ]{1,2}
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-size
  struct BackgroundSizeLengths : Pair<BackgroundSizeLength>
  {
    using Pair::Pair;

    KRYS_NODISCARD const BackgroundSizeLength &Width() const noexcept
    {
      return First();
    }

    KRYS_NODISCARD const BackgroundSizeLength &Height() const noexcept
    {
      return Second();
    }
  };
}

namespace krys::web::css::traits
{
  /// @brief A lone width is given an `auto` height.
  template <>
  struct Parse<specified::BackgroundSizeLengths>
  {
    KRYS_NODISCARD Maybe<specified::BackgroundSizeLengths> operator()(TokenRange &, PropertyParserState &,
                                                                      const NumberParsingOptions &) noexcept;
  };
}
