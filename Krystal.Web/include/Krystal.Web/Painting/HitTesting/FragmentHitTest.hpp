#pragma once

#include "Krystal.Web/Painting/FragmentPainter.hpp"

namespace krys::web
{
  class HitTestLocation;
  class HitTestRequest;
  class HitTestResult;
}

namespace krys::web::layout
{
  class BoxTree;
  struct BoxFragment;
}

namespace krys::web::painting
{
  class FragmentPlacement;

  /// @brief Finds what's at @p location, in the document (and at @p pointInView, in the view), among the
  /// fragments under @p root, laid out from
  /// @p tree and placed in @p placement: in the reverse of the order they're painted in, each where it's
  /// scrolled and transformed to, if nothing clips it there. Outside all of them, that's the root element for
  /// a pointer that's down or over the view.
  /// @return Whether a hit was found that nothing under it is looked for past.
  /// @see https://drafts.csswg.org/cssom-view/#dom-document-elementfrompoint
  bool HitTestFragmentTree(const layout::BoxTree &tree, const layout::BoxFragment &root,
                           const FragmentScrollStates &scrollStates, const FragmentPlacement &placement,
                           const HitTestRequest &request, const HitTestLocation &location, PointF pointInView,
                           HitTestResult &result) noexcept;
}
