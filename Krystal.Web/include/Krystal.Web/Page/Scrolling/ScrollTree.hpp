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
    Element *ScrolledElement {nullptr};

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

    /// @brief The elements in it with snap areas, which it snaps to if it's a scroll snap container.
    List<Element *> SnapElements;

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
    HashMap<const layout::Box *, size_t> _byContainer;
    List<Element *> _viewportSnapElements;
    uint64 _id;

  public:
    /// @brief Finds the scroll containers among @p root, an initial containing block's fragment of @p tree,
    /// whose fragments are where @p placement has them.
    ScrollTree(const layout::BoxTree &tree, const layout::BoxFragment &root,
               const painting::FragmentPlacement &placement) noexcept;

    /// @brief Makes it that of @p root instead, in the memory it has.
    void FindAgain(const layout::BoxTree &tree, const layout::BoxFragment &root,
                   const painting::FragmentPlacement &placement) noexcept;

    /// @brief What tells it from the trees of other layouts.
    KRYS_NODISCARD uint64 Id() const noexcept
    {
      return _id;
    }

    KRYS_NODISCARD Span<const ScrollNode> Nodes() const noexcept
    {
      return _nodes;
    }

    /// @brief The elements with snap areas that move with the viewport, which it may snap to.
    KRYS_NODISCARD Span<Element *const> ViewportSnapElements() const noexcept
    {
      return _viewportSnapElements;
    }

    /// @brief @p element's scroll container, or null if its box isn't one.
    KRYS_NODISCARD const ScrollNode *NodeOf(const Element &element) const noexcept;

    /// @brief The index of the innermost scroll container that moves @p box: around it by containing blocks,
    /// as an absolutely positioned box doesn't move with what's between it and its own. It's null if that's
    /// the viewport or nothing.
    KRYS_NODISCARD Maybe<size_t> IndexAround(const layout::Box &box) const noexcept;

    /// @brief Whether @p element is neither in a scroll container nor holds one, or anything with a snap
    /// area.
    KRYS_NODISCARD bool IsApartFrom(const Element &element) const noexcept;

    /// @brief The elements of the scroll container at @p index and those it moves with, innermost first.
    KRYS_NODISCARD List<Element *> ElementsFrom(Maybe<size_t> index) const noexcept;

    /// @brief The same from @p element's scroll container, or none if its box isn't one.
    KRYS_NODISCARD List<Element *> ElementsFrom(const Element &element) const noexcept;
  };
}
