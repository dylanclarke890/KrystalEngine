#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  enum class LogicalBoxAxis : uint8;
}

namespace krys::web::css::used
{
  /// @brief What a box is aligned in, which `self-start`, `self-end`, `left`, `right`, `flow-start` and
  /// `flow-end` are resolved against.
  struct SelfAlignmentContext
  {
    /// @brief The alignment container's axis that the box is aligned in.
    LogicalBoxAxis ContainerAxis;
    WritingMode ContainerWritingMode;
    /// @brief The aligned box's.
    WritingMode SubjectWritingMode;
    /// @brief Whether `flow-start` and `flow-end` are the axis's end and start: a flex container's cross
    /// start and end with `wrap-reverse`.
    bool FlowReversed {false};
  };

  /// @brief What a box's content is aligned in, which `left`, `right`, `flow-start` and `flow-end` are
  /// resolved against.
  struct ContentAlignmentContext
  {
    /// @brief The box's axis that its content is aligned in.
    LogicalBoxAxis ContainerAxis;
    WritingMode ContainerWritingMode;
    /// @brief Whether `flow-start` and `flow-end` are the axis's end and start: a flex container's main
    /// start and end when its direction is reversed, or its cross start and end with `wrap-reverse`.
    bool FlowReversed {false};
  };

  /// @brief Whether `left` (if @p left) or `right` is the start of @p axis in @p writingMode: they're
  /// line-left and line-right in the inline axis and the physical edges in a horizontal block axis, and both
  /// behave as start in a vertical block axis, which isn't parallel to the left-right axis.
  // https://drafts.csswg.org/css-align/#valdef-justify-content-left
  KRYS_NODISCARD bool LeftOrRightIsStart(bool left, LogicalBoxAxis axis, WritingMode writingMode) noexcept;
}
