#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Contain/Computed/Contain.hpp"
#include "Krystal.Web/Css/Contain/Computed/ContainerType.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `contain`: @p contain with the containment @p containerType adds.
  // https://drafts.csswg.org/css-conditional-5/#container-type
  KRYS_NODISCARD computed::Contain Contain(computed::Contain contain,
                                           computed::ContainerType containerType) noexcept;

  /// @brief The used `contain` of @p style.
  KRYS_NODISCARD computed::Contain Contain(const ComputedStyle &style) noexcept;
}
