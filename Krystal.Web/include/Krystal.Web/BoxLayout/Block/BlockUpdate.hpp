#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Element;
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

  /// @brief Makes the box of @p element again and lays it out in place, for what's marked in it: in
  /// @p tree, and in @p root, its fragments in a viewport of @p viewportSize at the page scale @p pageScale.
  /// It must be a block in a flow of others, or a row in the middle of a table with nothing but its cells'
  /// widths to go by. What comes after it moves by how much higher it gets, and what's around it, which must
  /// be as high as its content, grows.
  /// @param changedArea Set to a rectangle in @p root around what may be painted differently once it's done,
  /// or null if that's not known.
  /// If @p changedIn is given, it's the element in @p element that has changed, or null if that's @p element
  /// itself: only its boxes are made again. It's set for the next to be tried around this one.
  KRYS_NODISCARD InPlaceUpdate UpdateBlockInPlace(BoxTree &tree, BoxFragment &root, Element &element,
                                                  LayoutSize viewportSize, float pageScale,
                                                  Maybe<LayoutRect> *changedArea = nullptr,
                                                  Element **changedIn = nullptr) noexcept;
}
