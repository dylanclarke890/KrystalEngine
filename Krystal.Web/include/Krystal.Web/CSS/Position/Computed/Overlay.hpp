#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  /// @brief Whether an element in the top layer is rendered there.
  /// @see https://drafts.csswg.org/css-position-4/#overlay
  enum class Overlay : bool
  {
    None,
    Auto,
  };

  consteval Overlay MaxEnumValue(Overlay) noexcept
  {
    return Overlay::Auto;
  }

  consteval auto EnumKeywords(Overlay) noexcept
  {
    return KeywordTable<Overlay>({
      {Overlay::None, KeywordId::None},
      {Overlay::Auto, KeywordId::Auto},
    });
  }

  KRYS_NODISCARD constexpr Overlay InitialOverlay() noexcept
  {
    return Overlay::None;
  }
}

namespace krys::web::css::traits
{
  /// @brief Discrete, except that it is `auto` everywhere between the ends.
  /// @see https://drafts.csswg.org/css-position-4/#overlay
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
