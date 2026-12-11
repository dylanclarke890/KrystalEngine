#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+ConstructionInlines.hpp"

namespace krys::web::css
{
  inline ComputedStyle::ComputedStyle(CreateDefaultStyleTag tag) noexcept : ComputedStyleProperties {tag}
  {
  }

  inline ComputedStyle::ComputedStyle(const ComputedStyle &other, CloneTag tag) noexcept
      : ComputedStyleProperties {other, tag}
  {
  }

  inline ComputedStyle::ComputedStyle(ComputedStyle &a, ComputedStyle &&b) noexcept
      : ComputedStyleProperties {a, krys::move(b)}
  {
  }

  inline ComputedStyle::ComputedStyle(ComputedStyle &&) noexcept = default;

  inline ComputedStyle &ComputedStyle::operator=(ComputedStyle &&) noexcept = default;
}
