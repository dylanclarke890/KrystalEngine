#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"

namespace krys::web
{
  class Document;
  class Element;
  class Node;
}

namespace krys::web::layout
{
  class Box;
  class InitialContainingBlock;

  /// @brief The box tree a document generates, built straight from its nodes and their computed styles, with
  /// no render tree in between.
  /// @note So far it generates block boxes (`display: block` or `flow-root`, in flow or floated, not
  /// absolutely positioned), inline boxes (`display: inline`), line breaks and text, wrapping inline-level
  /// content next to in-flow block-level boxes in anonymous block boxes. Any other element is left out with
  /// its subtree, as are in-flow block-level boxes inside inline boxes. Text isn't transformed
  /// (`text-transform`).
  /// @see https://drafts.csswg.org/css-display-3/#box-tree
  class BoxTree
  {
  private:
    Ref<Document> _document;
    UniquePtr<InitialContainingBlock> _root;
    HashMap<const Box *, Ref<Node>> _nodes;

  public:
    BoxTree(BoxTree &&) noexcept;

    BoxTree &operator=(BoxTree &&) noexcept;

    ~BoxTree() noexcept;

    /// @brief Builds the box tree of @p document, whose styles must be up to date.
    KRYS_NODISCARD static BoxTree Build(Document &document) noexcept;

    KRYS_NODISCARD Document &GetDocument() const noexcept;

    /// @brief The initial containing block, the box tree's root.
    /// @see https://drafts.csswg.org/css-display-3/#initial-containing-block
    KRYS_NODISCARD const InitialContainingBlock &Root() const noexcept
    {
      return *_root;
    }

    /// @brief The node that generated @p box: an element or a text node, or null for an anonymous box or
    /// the initial containing block.
    KRYS_NODISCARD Node *GeneratingNode(const Box &box) const noexcept;

    /// @brief The element that generated @p box, or null if no element did.
    KRYS_NODISCARD Element *GeneratingElement(const Box &box) const noexcept;

  private:
    BoxTree(Document &document, UniquePtr<InitialContainingBlock> root) noexcept;
  };
}
