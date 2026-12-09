#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Contain/Generic/ContentVisibility.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  // <'content-visibility'> = visible | auto | hidden
  // https://drafts.csswg.org/css-contain-2/#propdef-content-visibility
  using ContentVisibility = css::ContentVisibility;
}

namespace krys::web::css::traits
{
  /// @brief Discrete, except that `hidden` holds only at its own end.
  // https://drafts.csswg.org/css-contain-3/#content-visibility-animation
  template <>
  struct Blend<computed::ContentVisibility>
  {
    constexpr static bool HasOwnDiscreteSteps = true;

    KRYS_NODISCARD static bool CanBlend(computed::ContentVisibility, computed::ContentVisibility) noexcept
    {
      return false;
    }

    KRYS_NODISCARD computed::ContentVisibility operator()(computed::ContentVisibility from,
                                                          computed::ContentVisibility to,
                                                          const BlendingContext &context) noexcept;
  };
}
