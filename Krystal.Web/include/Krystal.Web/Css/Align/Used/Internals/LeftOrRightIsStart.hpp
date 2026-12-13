#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  enum class LogicalBoxAxis : uint8;
}

namespace krys::web::css::used::detail
{
  /// @brief Whether `left` (if @p left) or `right` is the start of @p axis in @p writingMode: they're
  /// line-left and line-right in the inline axis and the physical edges in a horizontal block axis, and both
  /// behave as start in a vertical block axis, which isn't parallel to the left-right axis.
  // https://drafts.csswg.org/css-align/#valdef-justify-content-left
  KRYS_NODISCARD bool LeftOrRightIsStart(bool left, LogicalBoxAxis axis, WritingMode writingMode) noexcept;
}
