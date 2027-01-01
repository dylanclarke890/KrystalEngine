#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Box/Computed/Margin.hpp"
#include "Krystal.Web/CSS/Position/Computed/Inset.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::layout
{
  struct BoxFragment;
}

namespace krys::web::painting
{
  /// @brief The first fragment of @p element's box, or null if it has no block-level or atomic inline-level
  /// one, or its document's box layout isn't in use or is out of date.
  KRYS_NODISCARD const layout::BoxFragment *PlacedBoxOf(const Element &element) noexcept;

  /// @brief The used padding of the box of @p fragment.
  KRYS_NODISCARD RectEdges<LayoutUnit> UsedPaddingOf(const layout::BoxFragment &fragment) noexcept;

  /// @brief The size of the border box of the box of @p fragment, or if @p isContentBox, its content box.
  KRYS_NODISCARD LayoutSize UsedSizeOf(const layout::BoxFragment &fragment, bool isContentBox) noexcept;

  /// @brief The used value of @p value, the margin on @p side of the box of @p fragment, which @p element
  /// generates.
  KRYS_NODISCARD LayoutUnit UsedMarginOf(const Element &element, const layout::BoxFragment &fragment,
                                         const css::computed::MarginEdge &value, BoxSide side) noexcept;

  /// @brief The used value of @p value, the inset of @p element's box on @p side, or null if its resolved
  /// value is its computed one. The box is laid out.
  /// @see https://drafts.csswg.org/cssom-1/#resolved-value-special-case-property-like-top
  KRYS_NODISCARD Maybe<LayoutUnit> UsedInsetOf(const Element &element, const css::computed::InsetEdge &value,
                                               BoxSide side) noexcept;

  /// @brief What the transforms of @p element's box are relative to, the @p transformBox of it, or null if it
  /// has none, or its document's box layout isn't in use or is out of date.
  KRYS_NODISCARD Maybe<RectF> TransformReferenceBoxOf(const Element &element,
                                                      css::computed::TransformBox transformBox) noexcept;
}
