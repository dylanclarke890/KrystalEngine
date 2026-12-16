#pragma once

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include <utility>

namespace krys::web::css
{
  inline ComputedStyleBase::ComputedStyleBase(CreateDefaultStyleTag) noexcept
      : _nonInheritedData(computed::NonInheritedData::Create()),
        _rareInheritedData(computed::RareInheritedData::Create()),
        _inheritedData(computed::InheritedData::Create()), _svgStyle(computed::SVGRenderStyle::Create())
  {
  }

  inline ComputedStyleBase::ComputedStyleBase(const ComputedStyleBase &other, CloneTag) noexcept
      : _nonInheritedData(other._nonInheritedData), _nonInheritedFlags(other._nonInheritedFlags),
        _rareInheritedData(other._rareInheritedData), _inheritedData(other._inheritedData),
        _inheritedFlags(other._inheritedFlags), _svgStyle(other._svgStyle)
  {
  }

  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): its members are exchanged.
  inline ComputedStyleBase::ComputedStyleBase(ComputedStyleBase &a, ComputedStyleBase &&b) noexcept
      : _nonInheritedData(std::exchange(a._nonInheritedData, krys::move(b._nonInheritedData))),
        _nonInheritedFlags(std::exchange(a._nonInheritedFlags, b._nonInheritedFlags)),
        _rareInheritedData(std::exchange(a._rareInheritedData, krys::move(b._rareInheritedData))),
        _inheritedData(std::exchange(a._inheritedData, krys::move(b._inheritedData))),
        _inheritedFlags(std::exchange(a._inheritedFlags, b._inheritedFlags)),
        _svgStyle(std::exchange(a._svgStyle, krys::move(b._svgStyle))),
        _cachedPseudoStyles(std::exchange(a._cachedPseudoStyles, krys::move(b._cachedPseudoStyles)))
  {
  }

  inline ComputedStyleBase::ComputedStyleBase(ComputedStyleBase &&) noexcept = default;

  inline ComputedStyleBase &ComputedStyleBase::operator=(ComputedStyleBase &&) noexcept = default;
}
