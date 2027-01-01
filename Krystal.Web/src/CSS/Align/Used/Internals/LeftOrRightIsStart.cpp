#include "Krystal.Web/CSS/Align/Used/Internals/LeftOrRightIsStart.hpp"

#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::used::detail
{
  bool LeftOrRightIsStart(bool left, LogicalBoxAxis axis, WritingMode writingMode) noexcept
  {
    if (LogicalBoxAxis::Inline == axis)
    {
      // They're line-left and line-right there: in `sideways-lr`, whose lines run up, the bottom and the top.
      return writingMode.IsBidiLTR() == left;
    }
    if (writingMode.IsVertical())
    {
      return writingMode.IsBlockLeftToRight() == left;
    }
    return true;
  }
}
