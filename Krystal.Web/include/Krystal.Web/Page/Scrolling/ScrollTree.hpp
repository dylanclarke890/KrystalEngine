#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web
{
  class Element;

  namespace layout
  {
    class Box;
    class BoxTree;
    struct BoxFragment;
  }

  namespace painting
  {
    class FragmentPlacement;
  }

  /// @brief A scroll container as it's laid out: how far it can be scrolled, and what scrolls it.
  struct ScrollNode
  {
    const layout::Box *Container {nullptr};

    /// @brief The element whose box it is, which keeps how far it's scrolled.
    const Element *ScrolledElement {nullptr};

    /// @brief The index in its tree of the scroll container it moves with, or null if that's the viewport or
    /// nothing.
    Maybe<size_t> Parent;

    /// @brief The size of its scrollport.
    /// @see https://drafts.csswg.org/css-overflow-3/#scrollport
    SizeI VisibleSize;

    /// @brief The size of what it scrolls over.
    SizeI ContentsSize;

    /// @brief How far its scrollport is from the top left of what it scrolls over when it isn't scrolled, as
    /// it is when that overflows its left or top.
    PointI Origin;

    KRYS_NODISCARD ScrollPosition MinimumPosition() const noexcept;

    KRYS_NODISCARD ScrollPosition MaximumPosition() const noexcept;
  };

  /// @brief The scroll containers of a document's box layout, each with the one around it. It's built anew
  /// for each layout, and doesn't know how far they're scrolled.
  class ScrollTree
  {
    KRYS_NON_COPYABLE(ScrollTree);

  private:
    List<ScrollNode> _nodes;
    HashMap<const Element *, size_t> _indices;

  public:
    /// @brief Finds the scroll containers among @p root, an initial containing block's fragment of @p tree,
    /// whose fragments are where @p placement has them.
    ScrollTree(const layout::BoxTree &tree, const layout::BoxFragment &root,
               const painting::FragmentPlacement &placement) noexcept;

    KRYS_NODISCARD Span<const ScrollNode> Nodes() const noexcept
    {
      return _nodes;
    }

    /// @brief @p element's scroll container, or null if its box isn't one.
    KRYS_NODISCARD const ScrollNode *NodeOf(const Element &element) const noexcept;
  };
}
