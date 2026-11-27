#include "Krystal.Web/Dom/Ranges/LiveRangeUpdater.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Dom/Nodes/Attr.hpp"
#include "Krystal.Web/Dom/Nodes/CharacterData.hpp"
#include "Krystal.Web/Dom/Nodes/ContainerNode.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"
#include "Krystal.Web/Html/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/SelectionApi/Selection.hpp"

namespace krys::web::dom
{
  namespace
  {
    /// @brief The selections' ranges a mutation moved, told once the live ranges are all updated, since
    /// showing a selection can make ranges.
    class MovedSelectionRanges
    {
      List<Ref<Range>> _ranges;

    public:
      /// @brief Records @p range if it's a selection's and its boundary points aren't the ones given.
      void Record(Range &range, const Node *startContainer, size_t startOffset, const Node *endContainer,
                  size_t endOffset) noexcept
      {
        if (range.IsAssociatedWithSelection()
            && (range.StartContainer() != startContainer || range.StartOffset() != startOffset
                || range.EndContainer() != endContainer || range.EndOffset() != endOffset))
        {
          _ranges.push_back(ShareRef(range));
        }
      }

      ~MovedSelectionRanges() noexcept
      {
        for (auto &range : _ranges)
        {
          if (auto *selection = range->AssociatedSelection())
          {
            selection->BoundaryPointsWereMoved();
          }
        }
      }
    };
  }

  void LiveRangeUpdater::Created(Range &range) noexcept
  {
    range.StartContainer()->NodeDocument().LiveRanges().push_back(&range);
  }

  void LiveRangeUpdater::Destroyed(Range &range) noexcept
  {
    auto &liveRanges = range.StartContainer()->NodeDocument().LiveRanges();
    std::erase_if(liveRanges, [&range](const auto *liveRange) { return liveRange == &range; });
  }

  void LiveRangeUpdater::RootChanged(Document &oldDocument, Document &newDocument, Range &range) noexcept
  {
    std::erase_if(oldDocument.LiveRanges(), [&range](const auto *liveRange) { return liveRange == &range; });
    newDocument.LiveRanges().push_back(&range);
  }

  void LiveRangeUpdater::PreRemove(const Node &node) noexcept
  {
    // 1. Let parent be node's parent.
    auto *parent = node.ParentNode();
    // 2. Assert: parent is non-null.
    krys_debug_assert(parent != nullptr);

    // 3. Let index be node's index.
    auto index = TreeQueries::Index(node);

    MovedSelectionRanges moved;
    for (auto &range : node.NodeDocument().LiveRanges())
    {
      auto *originalStartContainer = range->StartContainer();
      auto *originalEndContainer = range->EndContainer();

      auto originalStartOffset = range->StartOffset();
      auto originalEndOffset = range->EndOffset();

      // 4. For each live range whose start node is an inclusive descendant of node, set its start to (parent,
      //    index).
      if (TreeQueries::IsInclusiveDescendant(*originalStartContainer, node))
      {
        range->_start = BoundaryPoint {ShareRef(*parent), index};
      }

      // 5. For each live range whose end node is an inclusive descendant of node, set its end to (parent,
      //    index).
      if (TreeQueries::IsInclusiveDescendant(*originalEndContainer, node))
      {
        range->_end = BoundaryPoint {ShareRef(*parent), index};
      }

      // 6. For each live range whose start node is parent and start offset is greater than index, decrease
      //    its start offset by 1.
      if (originalStartContainer == parent && originalStartOffset > index)
      {
        range->_start.Offset -= 1;
      }

      // 7. For each live range whose end node is parent and end offset is greater than index, decrease its
      //    end offset by 1.
      if (originalEndContainer == parent && originalEndOffset > index)
      {
        range->_end.Offset -= 1;
      }
      moved.Record(*range, originalStartContainer, originalStartOffset, originalEndContainer,
                   originalEndOffset);
    }
  }

  void LiveRangeUpdater::CharacterDataReplaced(CharacterData &characterData, size_t offset, size_t count,
                                               size_t newDataSize) noexcept
  {
    MovedSelectionRanges moved;
    for (auto &range : characterData.NodeDocument().LiveRanges())
    {
      auto *originalStartContainer = range->StartContainer();
      auto *originalEndContainer = range->EndContainer();

      auto originalStartOffset = range->StartOffset();
      auto originalEndOffset = range->EndOffset();

      if (originalStartContainer == &characterData)
      {
        // 8. For each live range whose start node is node and start offset is greater than offset but less
        //    than or equal to offset + count: set its start offset to offset.
        if (originalStartOffset > offset && originalStartOffset <= offset + count)
        {
          range->_start.Offset = offset;
        }
        // 10. For each live range whose start node is node and start offset is greater than offset + count:
        //     increase its start offset by data's length and decrease it by count.
        else if (originalStartOffset > offset + count)
        {
          range->_start.Offset += newDataSize;
          range->_start.Offset -= count;
        }
      }

      if (originalEndContainer == &characterData)
      {
        // 9. For each live range whose end node is node and end offset is greater than offset but less than
        //    or equal to offset + count: set its end offset to offset.
        if (originalEndOffset > offset && originalEndOffset <= offset + count)
        {
          range->_end.Offset = offset;
        }
        // 11. For each live range whose end node is node and end offset is greater than offset + count:
        //     increase its end offset by data's length and decrease it by count.
        else if (originalEndOffset > offset + count)
        {
          range->_end.Offset += newDataSize;
          range->_end.Offset -= count;
        }
      }
      moved.Record(*range, originalStartContainer, originalStartOffset, originalEndContainer,
                   originalEndOffset);
    }
  }

  void LiveRangeUpdater::NodeNormalized(Node &node, Text &removedText, size_t length) noexcept
  {
    auto *parent = removedText.ParentNode();

    auto index = TreeQueries::Index(removedText);
    MovedSelectionRanges moved;
    for (auto &range : node.NodeDocument().LiveRanges())
    {
      auto *originalStartContainer = range->StartContainer();
      auto *originalEndContainer = range->EndContainer();

      auto originalStartOffset = range->StartOffset();
      auto originalEndOffset = range->EndOffset();

      if (originalStartContainer == &removedText)
      {
        range->_start = BoundaryPoint {ShareRef(node), range->_start.Offset + length};
      }

      if (originalEndContainer == &removedText)
      {
        range->_end = BoundaryPoint {ShareRef(node), range->_end.Offset + length};
      }

      if (originalStartContainer == parent && originalStartOffset == index)
      {
        range->_start = BoundaryPoint {ShareRef(node), length};
      }

      if (originalEndContainer == parent && originalEndOffset == index)
      {
        range->_end = BoundaryPoint {ShareRef(node), length};
      }
      moved.Record(*range, originalStartContainer, originalStartOffset, originalEndContainer,
                   originalEndOffset);
    }
  }

  void LiveRangeUpdater::MovedBeforeNode(Node &movedBefore) noexcept
  {
    auto childIndex = TreeQueries::Index(movedBefore);
    auto *newParent = movedBefore.ParentNode();
    krys_debug_assert(newParent != nullptr);

    MovedSelectionRanges moved;
    for (auto range : movedBefore.NodeDocument().LiveRanges())
    {
      auto *originalStartContainer = range->StartContainer();
      auto *originalEndContainer = range->EndContainer();

      auto originalStartOffset = range->StartOffset();
      auto originalEndOffset = range->EndOffset();

      if (originalStartContainer == newParent && originalStartOffset > childIndex)
      {
        range->_start.Offset += 1;
      }

      if (originalEndContainer == newParent && originalEndOffset > childIndex)
      {
        range->_end.Offset += 1;
      }
      moved.Record(*range, originalStartContainer, originalStartOffset, originalEndContainer,
                   originalEndOffset);
    }
  }

  void LiveRangeUpdater::InsertedBeforeNode(Node &insertedBefore, size_t nodesInserted) noexcept
  {
    auto *newParent = insertedBefore.ParentNode();
    krys_debug_assert(newParent != nullptr);

    auto childIndex = TreeQueries::Index(insertedBefore);
    MovedSelectionRanges moved;
    for (auto &range : newParent->NodeDocument().LiveRanges())
    {
      auto *originalStartContainer = range->StartContainer();
      auto *originalEndContainer = range->EndContainer();

      auto originalStartOffset = range->StartOffset();
      auto originalEndOffset = range->EndOffset();

      if (originalStartContainer == newParent && originalStartOffset > childIndex)
      {
        range->_start.Offset += nodesInserted;
      }

      if (originalEndContainer == newParent && originalEndOffset > childIndex)
      {
        range->_end.Offset += nodesInserted;
      }
      moved.Record(*range, originalStartContainer, originalStartOffset, originalEndContainer,
                   originalEndOffset);
    }
  }

  void LiveRangeUpdater::SplitTextNode(Text &original, Text &newNode, size_t offset) noexcept
  {
    auto index = TreeQueries::Index(original);

    MovedSelectionRanges moved;
    for (auto &range : original.NodeDocument().LiveRanges())
    {
      auto *originalStartContainer = range->StartContainer();
      auto *originalEndContainer = range->EndContainer();

      auto originalStartOffset = range->StartOffset();
      auto originalEndOffset = range->EndOffset();

      // 7b. For each live range whose start node is node and start offset is greater than offset, set its
      //     start node to newNode and decrease its start offset by offset.
      if (originalStartContainer == &original && originalStartOffset > offset)
      {
        range->_start = BoundaryPoint {ShareRef(newNode), originalStartOffset - offset};
      }

      // 7c. For each live range whose end node is node and end offset is greater than offset, set its end
      //     node to newNode and decrease its end offset by offset.
      if (originalEndContainer == &original && originalEndOffset > offset)
      {
        range->_end = BoundaryPoint {ShareRef(newNode), originalEndOffset - offset};
      }

      // 7d. For each live range whose start node is parent and start offset is equal to the index of node
      //     plus 1, increase its start offset by 1.
      if (originalStartContainer == original.ParentNode() && originalStartOffset == index + 1uz)
      {
        range->_start.Offset += 1;
      }

      // 7e. For each live range whose end node is parent and end offset is equal to the index of node plus
      //     1, increase its end offset by 1.
      if (originalEndContainer == original.ParentNode() && originalEndOffset == index + 1uz)
      {
        range->_end.Offset += 1;
      }
      moved.Record(*range, originalStartContainer, originalStartOffset, originalEndContainer,
                   originalEndOffset);
    }
  }
}
