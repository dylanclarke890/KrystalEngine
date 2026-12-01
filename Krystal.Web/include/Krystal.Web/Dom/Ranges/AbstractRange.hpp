#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Dom/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/Dom/Ranges/SimpleRange.hpp"

namespace krys::web
{
  class Node;
}

namespace krys::web::dom
{
  /// @brief A range: a start and an end boundary point, static or live. It's also `NodeRange`, as every
  /// range here is one.
  /// @see https://dom.spec.whatwg.org/#interface-abstractrange
  /// @see https://dom.spec.whatwg.org/#interface-noderange
  /// @see https://dom.spec.whatwg.org/#concept-range
  class AbstractRange : public RefCounted<AbstractRange>
  {
  protected:
    /// @brief The start node and start offset.
    /// @see https://dom.spec.whatwg.org/#concept-range-start
    /// @see https://dom.spec.whatwg.org/#concept-range-start-node
    /// @see https://dom.spec.whatwg.org/#concept-range-start-offset
    BoundaryPoint _start;
    /// @brief The end node and end offset.
    /// @see https://dom.spec.whatwg.org/#concept-range-end
    /// @see https://dom.spec.whatwg.org/#concept-range-end-node
    /// @see https://dom.spec.whatwg.org/#concept-range-end-offset
    BoundaryPoint _end;

  protected:
    AbstractRange(BoundaryPoint start, BoundaryPoint end) noexcept
        : _start(krys::move(start)), _end(krys::move(end))
    {
    }

  public:
    virtual ~AbstractRange() noexcept = default;

#pragma region AbstractRange - https://dom.spec.whatwg.org/#abstractrange

    /// @brief Its start offset (a `NodeRange`'s get start offset).
    /// @see https://dom.spec.whatwg.org/#dom-range-startoffset
    /// @see https://dom.spec.whatwg.org/#abstractrange-get-start-offset
    KRYS_NODISCARD uint64 StartOffset() const noexcept
    {
      return _start.Offset;
    }

    /// @brief Its end offset (a `NodeRange`'s get end offset).
    /// @see https://dom.spec.whatwg.org/#dom-range-endoffset
    /// @see https://dom.spec.whatwg.org/#abstractrange-get-end-offset
    KRYS_NODISCARD uint64 EndOffset() const noexcept
    {
      return _end.Offset;
    }

    /// @brief Whether its start node is its end node and its start offset is its end offset.
    /// @see https://dom.spec.whatwg.org/#dom-range-collapsed
    /// @see https://dom.spec.whatwg.org/#range-collapsed
    /// @see https://dom.spec.whatwg.org/#abstractrange-get-collapsed
    KRYS_NODISCARD bool Collapsed() const noexcept
    {
      return _start.Container == _end.Container && _start.Offset == _end.Offset;
    }

#pragma endregion

#pragma region NodeRange - https://dom.spec.whatwg.org/#noderange

    /// @see https://dom.spec.whatwg.org/#dom-range-startcontainer
    KRYS_NODISCARD Node *StartContainer() const noexcept
    {
      return _start.Container.get();
    }

    /// @see https://dom.spec.whatwg.org/#dom-range-endcontainer
    KRYS_NODISCARD Node *EndContainer() const noexcept
    {
      return _end.Container.get();
    }

#pragma endregion

    /// @brief Whether it's a live `Range`, which follows changes to the tree.
    KRYS_NODISCARD virtual bool IsLiveRange() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD const BoundaryPoint &StartBoundaryPoint() const noexcept
    {
      return _start;
    }

    KRYS_NODISCARD const BoundaryPoint &EndBoundaryPoint() const noexcept
    {
      return _end;
    }
  };

  /// @brief The boundary points of @p range, as they are now.
  KRYS_NODISCARD inline SimpleRange CreateSimpleRange(const AbstractRange &range) noexcept
  {
    return {range.StartBoundaryPoint(), range.EndBoundaryPoint()};
  }
}
