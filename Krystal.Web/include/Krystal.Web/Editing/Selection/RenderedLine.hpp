#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Text/TextDirection.hpp"
#include "Krystal.Web/Editing/Selection/TextAffinity.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"

namespace krys::web
{
  class Node;
  class Position;
  class RenderedLeaf;
  class VisiblePosition;
}

namespace krys::web::layout
{
  struct BoxFragment;
}

namespace krys::web::painting
{
  class FragmentPlacement;
}

namespace krys::web
{
  /// @brief A line and what's on it, from the box layout if it's in use, or else from the render tree. It's
  /// only good until the next layout.
  // FIXME: The render tree's half goes with it.
  class RenderedLine : public RefCounted<RenderedLine>
  {
    friend class RenderedLeaf;

  public:
    enum class LeafType : uint8
    {
      Text,

      /// @brief A `<br>`.
      LineBreak,

      /// @brief An atomic inline-level box.
      AtomicBox,

      /// @brief Anything else, such as a `<wbr>` or a block in an inline box.
      Other,
    };

    struct Leaf
    {
      LeafType Type {LeafType::Other};

      /// @brief The node it's of, or null for generated content.
      web::Node *Node {nullptr};

      /// @brief For text, the range of its node's that it shows.
      uint32 Start {0};
      uint32 End {1};

      /// @brief Whether it's a line break, a `<br>` or one kept in text.
      bool IsLineBreak {false};
      bool IsListMarker {false};
      uint8 BidiLevel {0};

      /// @brief Where it is along its line, from its block container's left, or in vertical text its top.
      float Left {0.f};
      float Right {0.f};
    };

  private:
    /// @brief From line-left to line-right.
    List<Leaf> _leaves;

    /// @brief Their indices in the order of what's in the document.
    List<size_t> _order;
    inline_iterator::LineBoxIterator _lineBox;
    const painting::FragmentPlacement *_placement {nullptr};
    const layout::BoxFragment *_container {nullptr};
    size_t _index {0};
    bool _isHorizontal {true};
    float _height {0.f};

  public:
    explicit RenderedLine(const inline_iterator::LineBoxIterator &lineBox) noexcept;

    RenderedLine(const painting::FragmentPlacement &placement, const layout::BoxFragment &container,
                 size_t index) noexcept;

    KRYS_NODISCARD RenderedLeaf Leftmost() const noexcept;

    KRYS_NODISCARD RenderedLeaf Rightmost() const noexcept;

    /// @brief The first and last of what's on it in the order of the document, and of what's a node's.
    KRYS_NODISCARD RenderedLeaf First() const noexcept;

    KRYS_NODISCARD RenderedLeaf Last() const noexcept;

    KRYS_NODISCARD RenderedLeaf FirstWithNode() const noexcept;

    KRYS_NODISCARD RenderedLeaf LastWithNode() const noexcept;

    /// @brief The lines before and after it in its block container, or null.
    KRYS_NODISCARD RefPtr<const RenderedLine> Previous() const noexcept;

    KRYS_NODISCARD RefPtr<const RenderedLine> Next() const noexcept;

    KRYS_NODISCARD bool IsSameAs(const RenderedLine &other) const noexcept;

    /// @brief Whether it has a height and anything on it. One for floats alone has neither.
    KRYS_NODISCARD bool HasContent() const noexcept
    {
      return _height > 0 && !_leaves.empty();
    }

    /// @brief The index of the line among its block container's, in the box layout.
    KRYS_NODISCARD size_t Index() const noexcept
    {
      return _index;
    }

    /// @brief The position on it closest to @p lineDirectionPoint, how far along the line it is from the
    /// document's left (or top), and only among what's editable if @p editableOnly.
    KRYS_NODISCARD VisiblePosition PositionAt(float lineDirectionPoint, bool editableOnly) const noexcept;

    /// @brief The same in the box layout, with @p at from its block container's left (or top). A box on it is
    /// asked for the position at @p point, from the container's border box's top left.
    KRYS_NODISCARD VisiblePosition PositionInContainerAt(float at, LayoutPoint point,
                                                         bool editableOnly = false) const noexcept;

  private:
    KRYS_NODISCARD RenderedLeaf ClosestLeafInContainer(float at, bool editableOnly) const noexcept;

    void OrderLeaves() noexcept;

    /// @brief @p lineDirectionPoint from its block container's left, or in vertical text its top.
    KRYS_NODISCARD float InContainer(float lineDirectionPoint) const noexcept;
  };

  /// @brief What's on a line: a run of text, a line break or a box. It's empty if there's none.
  class RenderedLeaf
  {
  private:
    RefPtr<const RenderedLine> _line;
    size_t _index {0};

  public:
    RenderedLeaf() noexcept = default;

    RenderedLeaf(const RenderedLine &line, size_t index) noexcept : _line(ShareRefPtr(&line)), _index(index)
    {
    }

    KRYS_NODISCARD explicit operator bool() const noexcept
    {
      return _line != nullptr;
    }

    KRYS_NODISCARD bool operator==(const RenderedLeaf &other) const noexcept
    {
      return _line && other._line ? _index == other._index && _line->IsSameAs(*other._line)
                                  : !_line == !other._line;
    }

    KRYS_NODISCARD const RenderedLine &Line() const noexcept
    {
      return *_line;
    }

    KRYS_NODISCARD const RenderedLine::Leaf &Get() const noexcept
    {
      return _line->_leaves[_index];
    }

    KRYS_NODISCARD Node *GetNode() const noexcept
    {
      return Get().Node;
    }

    KRYS_NODISCARD bool IsText() const noexcept
    {
      return Get().Type == RenderedLine::LeafType::Text;
    }

    KRYS_NODISCARD bool IsBR() const noexcept
    {
      return Get().Type == RenderedLine::LeafType::LineBreak;
    }

    KRYS_NODISCARD bool IsAtomicBox() const noexcept
    {
      return Get().Type == RenderedLine::LeafType::AtomicBox;
    }

    KRYS_NODISCARD bool IsLineBreak() const noexcept
    {
      return Get().IsLineBreak;
    }

    KRYS_NODISCARD uint32 Start() const noexcept
    {
      return Get().Start;
    }

    KRYS_NODISCARD uint32 End() const noexcept
    {
      return Get().End;
    }

    KRYS_NODISCARD uint8 BidiLevel() const noexcept
    {
      return Get().BidiLevel;
    }

    KRYS_NODISCARD bool IsLeftToRight() const noexcept
    {
      return Get().BidiLevel % 2 == 0;
    }

    KRYS_NODISCARD text::TextDirection Direction() const noexcept
    {
      return IsLeftToRight() ? text::TextDirection::LTR : text::TextDirection::RTL;
    }

    KRYS_NODISCARD uint32 LeftmostOffset() const noexcept
    {
      return IsLeftToRight() ? Start() : End();
    }

    KRYS_NODISCARD uint32 RightmostOffset() const noexcept
    {
      return IsLeftToRight() ? End() : Start();
    }

    /// @brief For text, what it shows as it is in the document.
    KRYS_NODISCARD utf8_string OriginalText() const noexcept;

    /// @brief What's beside it on its line, or empty.
    KRYS_NODISCARD RenderedLeaf Leftward() const noexcept;

    KRYS_NODISCARD RenderedLeaf Rightward() const noexcept;

    KRYS_NODISCARD RenderedLeaf LeftwardIgnoringLineBreaks() const noexcept;

    KRYS_NODISCARD RenderedLeaf RightwardIgnoringLineBreaks() const noexcept;

    /// @brief What's before and after it on its line in the order of the document, or empty.
    KRYS_NODISCARD RenderedLeaf PreviousInOrder() const noexcept;

    KRYS_NODISCARD RenderedLeaf NextInOrder() const noexcept;
  };

  /// @brief Where a position is on a line: what it's in or beside, and the offset there.
  struct RenderedLeafAndOffset
  {
    RenderedLeaf Leaf {};
    uint32 Offset {0};
  };

  /// @brief @p position, or if it isn't editable, one that looks the same and is, if there's one.
  KRYS_NODISCARD Position PreferringEditable(const Position &position) noexcept;

  KRYS_NODISCARD RenderedLeafAndOffset RenderedLeafAt(const Position &position, Affinity affinity) noexcept;
}
