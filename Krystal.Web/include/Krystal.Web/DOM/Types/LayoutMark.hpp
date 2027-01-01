#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web::dom
{
  /// @brief What about a node has changed since the page was last laid out, or that something in it has.
  enum class LayoutMark : uint8
  {
    /// @brief It's drawn differently where it is.
    NeedsRepaint,
    /// @brief Its box is the same, but is or holds something of another size, or somewhere else.
    NeedsLayout,
    /// @brief Which boxes it has, if any, or what they're made from may be different.
    NeedsBoxes,
    /// @brief A node in it, in the composed tree, has one of the other marks.
    DescendantChanged,
  };

  consteval LayoutMark MaxEnumValue(LayoutMark) noexcept
  {
    return LayoutMark::DescendantChanged;
  }

  using LayoutMarks = EnumSet<LayoutMark>;
}
