#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"

namespace krys::web::painting
{
  /// @brief How far the selection covers a box, as the render tree's renderers keep it.
  enum class FragmentSelectionState : uint8
  {
    None,
    Start,
    Inside,
    End,
    Both,
  };

  /// @brief The selection's state for each box it covers, as the render tree's selection sets them: its
  /// start and end boxes', the leaves between them inside it, and each block containing one taking on its
  /// state.
  struct FragmentSelectionStates
  {
    HashMap<const layout::Box *, FragmentSelectionState> States;

    /// @brief Where it starts and ends, as offsets into its start and end boxes' nodes.
    uint64 StartOffset {0};
    uint64 EndOffset {0};

    /// @brief The root editable element of the node it starts in, which is a selection root.
    const Element *StartEditableRoot {nullptr};

    /// @brief Where each box's fragment's border box is, from the initial containing block's, unscrolled.
    HashMap<const layout::Box *, LayoutPoint> Offsets;

    /// @brief The floats in each block formatting context, by the box establishing it: their margin boxes,
    /// from the initial containing block's border box, unscrolled, and whether they float left.
    HashMap<const layout::Box *, List<Pair<LayoutRect, bool>>> Floats;

    KRYS_NODISCARD FragmentSelectionState Of(const layout::Box &box) const noexcept
    {
      auto it = States.find(&box);
      return it != States.end() ? it->second : FragmentSelectionState::None;
    }
  };

  /// @brief The boxes the selection from @p start to @p end covers in @p tree, as the render tree's
  /// selection works them out from the renderers of its start and end nodes.
  KRYS_NODISCARD FragmentSelectionStates CollectFragmentSelectionStates(const layout::BoxTree &tree,
                                                                        const Position &start,
                                                                        const Position &end) noexcept;

  /// @brief Records where the fragments under @p fragment, which is at @p offset, are, and the floats in
  /// each block formatting context, for filling the selection's gaps beside them.
  void CollectFragmentSelectionGeometry(FragmentSelectionStates &states, const layout::BoxFragment &fragment,
                                        LayoutPoint offset) noexcept;

  /// @brief The selection's state for @p item, a leaf on a line: its box's, or for text how far the
  /// selection covers the part of its box's text it shows.
  KRYS_NODISCARD FragmentSelectionState FragmentItemSelectionState(const layout::InlineFragment &item,
                                                                   const FragmentPaintScope &scope) noexcept;

  /// @brief Whether @p item is a leaf on its line: text, a line break or an atomic inline-level box.
  KRYS_NODISCARD bool IsFragmentLineLeaf(const layout::InlineFragment &item) noexcept;

  /// @brief The selection's background colour for @p box, as the render tree's renderers give it: none if
  /// it can't be selected, else that of `::selection` on it (or the element it's in, if it's anonymous),
  /// or the theme's.
  KRYS_NODISCARD Colour FragmentSelectionBackgroundColour(const layout::Box &box,
                                                          const FragmentPaintScope &scope) noexcept;

  /// @brief Whether a replaced box in @p state is selected, as the render tree's replaced renderers have
  /// it: inside the selection, or where it starts before it or ends after it. (A selection ending in one
  /// always ends after it: one ending before it ends in what's before it instead.)
  KRYS_NODISCARD bool IsFragmentReplacedSelected(FragmentSelectionState state,
                                                 const FragmentPaintScope &scope) noexcept;

  /// @brief Whether @p style masks its box: with an image in a mask layer, or a mask border.
  /// @see https://drafts.csswg.org/css-masking-1/#masking
  KRYS_NODISCARD bool HasFragmentMask(const css::ComputedStyle &style) noexcept;

  /// @brief Fills the gaps in the selection inside @p fragment, at @p offset, if it's a selection root the
  /// selection is in.
  void PaintFragmentSelectionGaps(GraphicsContext &context, const layout::BoxFragment &fragment,
                                  LayoutPoint offset, const FragmentPaintScope &scope,
                                  float deviceScaleFactor) noexcept;

  /// @brief The rectangle around what PaintFragmentSelectionGaps fills for @p fragment, from its border box,
  /// or null if that's nothing.
  KRYS_NODISCARD Maybe<RectF> FragmentSelectionGapBounds(const layout::BoxFragment &fragment,
                                                         const FragmentPaintScope &scope) noexcept;
}
