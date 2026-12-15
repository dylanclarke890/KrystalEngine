#include "Krystal.Web/CSS/Align/Used/Internals/LeftOrRightIsStart.hpp"

#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::used::detail
{
  bool LeftOrRightIsStart(bool left, LogicalBoxAxis axis, WritingMode writingMode) noexcept
  {
    if (LogicalBoxAxis::Inline == axis)
    {
      return writingMode.IsLogicalLeftInlineStart() == left;
    }
    if (writingMode.IsVertical())
    {
      return writingMode.IsBlockLeftToRight() == left;
    }
    return true;
  }
}
