#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"

namespace krys::web::css
{
  bool ComputedStyleProperties::operator==(const ComputedStyleProperties &other) const noexcept
  {
    return _rareInheritedData == other._rareInheritedData && _inheritedFlags == other._inheritedFlags
           && _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags
           && _inheritedData == other._inheritedData && _svgData == other._svgData;
  }

  void ComputedStyleProperties::CopyNonInheritedFrom(const ComputedStyleProperties &other) noexcept
  {
    _nonInheritedData = other._nonInheritedData;
    _nonInheritedFlags.CopyNonInheritedFrom(other._nonInheritedFlags);
    if (_svgData.get() != other._svgData.get())
    {
      _svgData.Access().CopyNonInheritedFrom(*other._svgData);
    }
  }

  bool ComputedStyleProperties::NonInheritedEqual(const ComputedStyleProperties &other) const noexcept
  {
    return _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags
           && (_svgData.get() == other._svgData.get() || _svgData->NonInheritedEqual(*other._svgData));
  }

  bool ComputedStyleProperties::InheritedEqualFastPath(const ComputedStyleProperties &other) const noexcept
  {
    return _inheritedFlags.Visibility == other._inheritedFlags.Visibility
           && _inheritedFlags.HasExplicitlySetColor == other._inheritedFlags.HasExplicitlySetColor
           && _inheritedData == other._inheritedData;
  }

  bool ComputedStyleProperties::InheritedEqual(const ComputedStyleProperties &other) const noexcept
  {
    return _rareInheritedData == other._rareInheritedData
           && _inheritedFlags.PointerEvents == other._inheritedFlags.PointerEvents
           && _inheritedFlags.CursorType == other._inheritedFlags.CursorType
           && (_svgData.get() == other._svgData.get() || _svgData->InheritedEqual(*other._svgData));
  }
}
