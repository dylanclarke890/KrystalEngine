#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"

namespace krys::web
{
  class Document;
  class Element;
}

namespace krys::web::layout
{
  class Box;
  class InitialContainingBlock;

  /// @brief The box tree a document generates, built straight from its elements and their computed styles,
  /// with no render tree in between.
  /// @note Only in-flow block boxes (`display: block` or `flow-root`, not floated or absolutely positioned)
  /// are generated so far; any other element is left out with its subtree, and text is ignored.
  /// @see https://drafts.csswg.org/css-display-3/#box-tree
  class BoxTree
  {
  private:
    UniquePtr<InitialContainingBlock> _root;
    HashMap<const Box *, Ref<Element>> _elements;

  public:
    BoxTree(BoxTree &&) noexcept;

    BoxTree &operator=(BoxTree &&) noexcept;

    ~BoxTree() noexcept;

    /// @brief Builds the box tree of @p document, whose styles must be up to date.
    KRYS_NODISCARD static BoxTree Build(const Document &document) noexcept;

    /// @brief The initial containing block, the box tree's root.
    /// @see https://drafts.csswg.org/css-display-3/#initial-containing-block
    KRYS_NODISCARD const InitialContainingBlock &Root() const noexcept
    {
      return *_root;
    }

    /// @brief The element that generated @p box, or null for the initial containing block.
    KRYS_NODISCARD const Element *GeneratingElement(const Box &box) const noexcept;

  private:
    explicit BoxTree(UniquePtr<InitialContainingBlock> root) noexcept;
  };
}
