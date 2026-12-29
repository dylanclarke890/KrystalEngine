#pragma once

#include "Krystal.Core/Attributes.hpp"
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

  /// @brief What came of updating a box in place.
  enum class InPlaceUpdate : uint8
  {
    /// @brief Nothing is different: it decides more than what's after it moves by.
    NotDone,
    /// @brief The trees are up to date.
    Done,
    /// @brief The boxes are up to date, but the page must be laid out again.
    NeedsLayout,
  };

  consteval InPlaceUpdate MaxEnumValue(InPlaceUpdate) noexcept
  {
    return InPlaceUpdate::NeedsLayout;
  }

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

  /// @brief Makes the box of @p element again and lays it out in place, for what's marked in it: in
  /// @p tree, and in @p root, its fragments in a viewport of @p viewportSize at the page scale @p pageScale.
  /// It must be a block in a flow of others, or a row in the middle of a table with nothing but its cells'
  /// widths to go by. What comes after it moves by how much higher it gets, and what's around it, which must
  /// be as high as its content, grows.
  /// @param change Set to what may be painted differently once it's done.
  /// If @p changedIn is given, it's the element in @p element that has changed, or null if that's @p element
  /// itself: only its boxes are made again. It's set for the next to be tried around this one.
  KRYS_NODISCARD InPlaceUpdate UpdateBlockInPlace(BoxTree &tree, BoxFragment &root, Element &element,
                                                  LayoutSize viewportSize, float pageScale,
                                                  InPlaceChange *change = nullptr,
                                                  Element **changedIn = nullptr) noexcept;
}
