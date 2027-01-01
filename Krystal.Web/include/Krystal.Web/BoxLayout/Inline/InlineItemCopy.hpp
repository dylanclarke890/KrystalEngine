#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::layout
{
  class ElementBox;
  class InlineContentCache;

  /// @brief Gives @p cache, @p box's, which has none, the inline items that were found in @p oldBox, whose
  /// place it has, if they'd be found in it all the same: what they are, and how wide, doesn't go by how wide
  /// or where it is.
  void CopyInlineItems(const ElementBox &oldBox, const ElementBox &box, InlineContentCache &cache) noexcept;
}
