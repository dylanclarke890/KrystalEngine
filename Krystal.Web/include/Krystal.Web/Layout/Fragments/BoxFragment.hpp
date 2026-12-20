#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  class Box;
  class BoxTree;

  /// @brief A box fragment: what laying out a box produced, read-only once layout is done.
  /// @see https://drafts.csswg.org/css-break-4/#box-fragment
  struct BoxFragment
  {
    /// @brief The box this fragment is a fragment of.
    CheckedPtr<const Box> GeneratingBox;

    /// @brief The border box, relative to the parent fragment's border box.
    LayoutRect BorderBoxRect;

    List<BoxFragment> Children;
  };

  /// @brief A text dump of @p fragment and its descendants, one line each: `div#id at (x,y) size wxh`.
  KRYS_NODISCARD utf8_string DumpFragmentTree(const BoxFragment &fragment, const BoxTree &tree) noexcept;
}
