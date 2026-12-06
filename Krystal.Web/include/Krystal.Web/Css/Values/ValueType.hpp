#pragma once

#include "Krystal.Core/Enum.hpp"

namespace krys::web::css
{
  /// @brief The class of a `Value`, which its operations switch on to reach the class's own version.
  enum class ValueType : uint8
  {
    Attr,
    BorderImageSlice,
    BorderImageWidth,
    Counter,
    CrossFade,
    CursorImage,
    CustomProperty,
    FilterImage,
    FontFaceSrcLocal,
    FontFaceSrcResource,
    FontFeature,
    FontStyleRange,
    FontStyleWithAngle,
    FontVariation,
    Function,
    Gradient,
    GridAutoRepeat,
    GridIntegerRepeat,
    GridLine,
    GridLineNames,
    Image,
    ImageSet,
    ImageSetOption,
    PaintImage,
    PendingSubstitution,
    Primitive,
    Quad,
    Rect,
    Scroll,
    Subgrid,
    TransformList,
    Typed,
    UnicodeRange,
    Url,
    ValueList,
    ValuePair,
    VariableReference,
    View,
  };

  consteval ValueType MaxEnumValue(ValueType) noexcept
  {
    return ValueType::View;
  }
}
