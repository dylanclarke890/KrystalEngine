#include "Krystal.Web/Css/Align/Used/Internals/AlignmentContext.hpp"

#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::used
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
