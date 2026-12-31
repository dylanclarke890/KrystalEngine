#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Element;
  class Node;
}

namespace krys::web::layout
{
  class BoxTree;

  /// @brief What may be painted differently once a box has been updated in place.
  struct InPlaceChange
  {
    /// @brief A rectangle in the root's fragment around it, but for what's in these, or null if it's not
    /// known: then it's in the layer that the box is in.
    Maybe<LayoutRect> Area;

    /// @brief The nodes whose boxes' own layers have moved, or have something else in them.
    SmallList<Node *, 4> Layers;

    /// @brief Whether which layers there are, and where, is as it was: none is in what was laid out, or
    /// moved.
    bool KeepsLayers {false};
  };

  /// @brief What updates in place have left to SettleUpdatedBlocks, and what came of that.
  struct UpdatedBlocks
  {
    /// @brief That the child of a fragment at an index has grown, and what comes after it is to move.
    struct Growth
    {
      size_t Index;
      LayoutUnit Height;
    };

    HashMap<BoxFragment *, SmallList<Growth, 2>> Growths;

    /// @brief The index of the last child of a fragment that has something in it to settle.
    HashMap<const BoxFragment *, size_t> LastUnsettled;

    /// @brief What's painted differently now that what comes after those has moved, if anything has.
    Maybe<InPlaceChange> Moved;
  };

  /// @brief Makes the box of @p element again and lays it out in place, for what's marked in it: in
  /// @p tree, and in @p root, its fragments in a viewport of @p viewportSize.
  /// It must be a block in a flow of others, or a row in the middle of a table with nothing but its cells'
  /// widths to go by. What comes after it moves by how much higher it gets, and what's around it, which must
  /// be as high as its content, grows; SettleUpdatedBlocks must then be called, once for any number of these.
  /// @param change Set to what may be painted differently once it's done.
  /// If @p changedIn is given, it's the element in @p element that has changed, or null if that's @p element
  /// itself: only its boxes are made again. It's set for the next to be tried around this one.
  /// @return Whether it could; if not, nothing is different: it decides more than what's after it moves by.
  KRYS_NODISCARD bool UpdateBlockInPlace(BoxTree &tree, BoxFragment &root, Element &element,
                                         LayoutSize viewportSize, UpdatedBlocks &blocks,
                                         InPlaceChange *change = nullptr,
                                         Element **changedIn = nullptr) noexcept;

  /// @brief Moves what comes after the blocks updated in place in @p root, and finds how far what's around
  /// them reaches, and paints, now.
  void SettleUpdatedBlocks(const BoxTree &tree, BoxFragment &root, UpdatedBlocks &blocks) noexcept;

  /// @brief Whether the page would have the scrollbars that @p root has if it was laid out again in a
  /// viewport of @p viewportSize, now that it reaches as far as it does and not as far as @p before.
  KRYS_NODISCARD bool KeepsScrollbars(const BoxFragment &root, LayoutRect before, LayoutSize viewportSize,
                                      float pageScale) noexcept;
}
