#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"

namespace krys::web::css
{
  bool ComputedStyleProperties::operator==(const ComputedStyleProperties &other) const noexcept
  {
    return _inheritedData == other._inheritedData && _inheritedFlags == other._inheritedFlags
           && _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags
           && _color == other._color;
  }

  void ComputedStyleProperties::CopyNonInheritedFrom(const ComputedStyleProperties &other) noexcept
  {
    _nonInheritedData = other._nonInheritedData;
    _nonInheritedFlags.CopyNonInheritedFrom(other._nonInheritedFlags);
  }

  bool ComputedStyleProperties::NonInheritedEqual(const ComputedStyleProperties &other) const noexcept
  {
    return _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags;
  }

  bool ComputedStyleProperties::InheritedEqualFastPath(const ComputedStyleProperties &other) const noexcept
  {
    return _inheritedFlags.Visibility == other._inheritedFlags.Visibility
           && _inheritedFlags.HasExplicitlySetColor == other._inheritedFlags.HasExplicitlySetColor
           && _color == other._color;
  }

  bool ComputedStyleProperties::InheritedEqual(const ComputedStyleProperties &other) const noexcept
  {
    return _inheritedData == other._inheritedData;
  }
}
