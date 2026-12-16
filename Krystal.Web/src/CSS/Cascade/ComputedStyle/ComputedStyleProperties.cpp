#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"

namespace krys::web::css
{
  bool ComputedStyleProperties::operator==(const ComputedStyleProperties &other) const noexcept
  {
    return _rareInheritedData == other._rareInheritedData && _inheritedFlags == other._inheritedFlags
           && _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags
           && _inheritedData == other._inheritedData && _svgStyle == other._svgStyle;
  }

  void ComputedStyleProperties::CopyNonInheritedFrom(const ComputedStyleProperties &other) noexcept
  {
    _nonInheritedData = other._nonInheritedData;
    _nonInheritedFlags.CopyNonInheritedFrom(other._nonInheritedFlags);
    if (_svgStyle.get() != other._svgStyle.get())
    {
      _svgStyle.Access().CopyNonInheritedFrom(*other._svgStyle);
    }
  }

  bool ComputedStyleProperties::NonInheritedEqual(const ComputedStyleProperties &other) const noexcept
  {
    return _nonInheritedData == other._nonInheritedData && _nonInheritedFlags == other._nonInheritedFlags
           && (_svgStyle.get() == other._svgStyle.get() || _svgStyle->NonInheritedEqual(*other._svgStyle));
  }

  bool ComputedStyleProperties::InheritedEqualFastPath(const ComputedStyleProperties &other) const noexcept
  {
    return _inheritedFlags.Visibility == other._inheritedFlags.Visibility
           && _inheritedFlags.HasExplicitlySetColor == other._inheritedFlags.HasExplicitlySetColor
           && (_inheritedData.get() == other._inheritedData.get()
               || _inheritedData->InheritedEqualFastPath(*other._inheritedData));
  }

  bool ComputedStyleProperties::InheritedEqual(const ComputedStyleProperties &other) const noexcept
  {
    return _rareInheritedData == other._rareInheritedData
           && _inheritedFlags.BorderCollapse == other._inheritedFlags.BorderCollapse
           && _inheritedFlags.CaptionSide == other._inheritedFlags.CaptionSide
           && _inheritedFlags.EmptyCells == other._inheritedFlags.EmptyCells
           && _inheritedFlags.ListStylePosition == other._inheritedFlags.ListStylePosition
           && _inheritedFlags.PointerEvents == other._inheritedFlags.PointerEvents
           && _inheritedFlags.PrintColorAdjust == other._inheritedFlags.PrintColorAdjust
           && _inheritedFlags.TextAlign == other._inheritedFlags.TextAlign
           && _inheritedFlags.TextTransform == other._inheritedFlags.TextTransform
           && _inheritedFlags.TextWrapMode == other._inheritedFlags.TextWrapMode
           && _inheritedFlags.TextWrapStyle == other._inheritedFlags.TextWrapStyle
           && _inheritedFlags.WhiteSpaceCollapse == other._inheritedFlags.WhiteSpaceCollapse
           && _inheritedFlags.TextDecorationLineInEffect == other._inheritedFlags.TextDecorationLineInEffect
           && _inheritedFlags.WritingMode == other._inheritedFlags.WritingMode
           && _inheritedFlags.CursorType == other._inheritedFlags.CursorType
           && (_inheritedData.get() == other._inheritedData.get()
               || _inheritedData->InheritedEqual(*other._inheritedData))
           && (_svgStyle.get() == other._svgStyle.get() || _svgStyle->InheritedEqual(*other._svgStyle));
  }
}
