#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::layout
{
  class BoxTree;

  /// @brief Makes the box of @p element again and lays it out in place, for what's marked in it: in
  /// @p tree, and in @p root, its fragments in a viewport of @p viewportSize at the page scale @p pageScale.
  /// What comes after it moves by how much higher it gets, and the blocks around it grow.
  /// @return Whether it did. If not, for anything but a block in a flow of others that are as high as their
  /// content, the page must be laid out again: but for what's marked, the tree can still be used for that.
  KRYS_NODISCARD bool UpdateBlockInPlace(BoxTree &tree, BoxFragment &root, Element &element,
                                         LayoutSize viewportSize, float pageScale) noexcept;
}
