#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextEmphasisFill.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextEmphasisMark.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ filled | open ] || [ dot | circle | double-circle | triangle | sesame ]`.
  struct TextEmphasisStyleKeywords : AnyOf<TextEmphasisFill, TextEmphasisMark>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD const Maybe<TextEmphasisFill> &Fill() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<TextEmphasisMark> &Mark() const noexcept
    {
      return Get<1>();
    }
  };
}
