#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Position/Generic/Overlay.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  // <'overlay'> = none | auto
  // https://drafts.csswg.org/css-position-4/#overlay
  using Overlay = css::Overlay;
}

namespace krys::web::css::traits
{
  /// @brief Discrete, except that it is `auto` everywhere between the ends.
  // https://drafts.csswg.org/css-position-4/#overlay
  template <>
  struct Blend<computed::Overlay>
  {
    constexpr static bool HasOwnDiscreteSteps = true;

    KRYS_NODISCARD static bool CanBlend(computed::Overlay, computed::Overlay) noexcept
    {
      return false;
    }

    KRYS_NODISCARD computed::Overlay operator()(computed::Overlay from, computed::Overlay to,
                                                const BlendingContext &context) noexcept;
  };
}
