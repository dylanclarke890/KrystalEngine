#pragma once

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include <utility>

namespace krys::web::css
{
  inline ComputedStyleBase::ComputedStyleBase(CreateDefaultStyleTag) noexcept
      : _color(computed::InitialColor())
  {
  }

  inline ComputedStyleBase::ComputedStyleBase(const ComputedStyleBase &other, CloneTag) noexcept
      : _nonInheritedData(other._nonInheritedData), _inheritedData(other._inheritedData),
        _color(other._color), _nonInheritedFlags(other._nonInheritedFlags),
        _inheritedFlags(other._inheritedFlags)
  {
  }

  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): its members are exchanged.
  inline ComputedStyleBase::ComputedStyleBase(ComputedStyleBase &a, ComputedStyleBase &&b) noexcept
      : _nonInheritedData(std::exchange(a._nonInheritedData, krys::move(b._nonInheritedData))),
        _inheritedData(std::exchange(a._inheritedData, krys::move(b._inheritedData))),
        _color(std::exchange(a._color, krys::move(b._color))),
        _nonInheritedFlags(std::exchange(a._nonInheritedFlags, b._nonInheritedFlags)),
        _inheritedFlags(std::exchange(a._inheritedFlags, b._inheritedFlags)),
        _cachedPseudoStyles(std::exchange(a._cachedPseudoStyles, krys::move(b._cachedPseudoStyles)))
  {
  }

  inline ComputedStyleBase::ComputedStyleBase(ComputedStyleBase &&) noexcept = default;

  inline ComputedStyleBase &ComputedStyleBase::operator=(ComputedStyleBase &&) noexcept = default;
}
