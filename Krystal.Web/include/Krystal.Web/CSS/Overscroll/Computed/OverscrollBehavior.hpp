#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-overscroll-1/#propdef-overscroll-behavior-x
  enum class OverscrollBehavior : uint8
  {
    Auto,
    Contain,
    None,
  };

  consteval OverscrollBehavior MaxEnumValue(OverscrollBehavior) noexcept
  {
    return OverscrollBehavior::None;
  }

  consteval auto EnumKeywords(OverscrollBehavior) noexcept
  {
    return KeywordTable<OverscrollBehavior>({
      {OverscrollBehavior::Auto, KeywordId::Auto},
      {OverscrollBehavior::Contain, KeywordId::Contain},
      {OverscrollBehavior::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr OverscrollBehavior InitialOverscrollBehaviorX() noexcept
  {
    return OverscrollBehavior::Auto;
  }

  KRYS_NODISCARD constexpr OverscrollBehavior InitialOverscrollBehaviorY() noexcept
  {
    return OverscrollBehavior::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::OverscrollBehavior>
  {
    KRYS_NODISCARD constexpr web::OverscrollBehavior
      operator()(computed::OverscrollBehavior value) const noexcept
    {
      switch (value)
      {
        case computed::OverscrollBehavior::Auto:    return web::OverscrollBehavior::Auto;
        case computed::OverscrollBehavior::Contain: return web::OverscrollBehavior::Contain;
        case computed::OverscrollBehavior::None:    return web::OverscrollBehavior::None;
      }
      krys_unreachable();
    }
  };
}
