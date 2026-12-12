#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The colour of the scrollbar's thumb, or invalid for `auto`.
  KRYS_NODISCARD Colour ScrollbarThumbColor(const ComputedStyle &style) noexcept;

  /// @brief The colour of the scrollbar's track, or invalid for `auto`.
  KRYS_NODISCARD Colour ScrollbarTrackColor(const ComputedStyle &style) noexcept;

  /// @brief The thumb and track colours of `scrollbar-color`, or nothing for `auto`.
  KRYS_NODISCARD Maybe<web::ScrollbarColor> ScrollbarColor(const ComputedStyle &style) noexcept;
}
