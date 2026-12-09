#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Display/Generic/Visibility.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  // <'visibility'> = visible | hidden | collapse
  // https://drafts.csswg.org/css-display-4/#propdef-visibility
  using Visibility = css::Visibility;
}

namespace krys::web::css::traits
{
  /// @brief Visible everywhere between the ends if either is `visible`, and discrete otherwise.
  // https://drafts.csswg.org/web-animations-1/#animating-visibility
  template <>
  struct Blend<computed::Visibility>
  {
    KRYS_NODISCARD static bool CanBlend(computed::Visibility from, computed::Visibility to) noexcept;

    KRYS_NODISCARD computed::Visibility operator()(computed::Visibility from, computed::Visibility to,
                                                   const BlendingContext &context) noexcept;
  };
}
