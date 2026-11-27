/*
 * Copyright (C) 2007-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2012 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"

namespace krys::web::dom
{
  struct BoundaryPoint;
  class Range;
  class StaticRange;
}

namespace krys::web
{
  class Document;
  class Frame;
  class Node;
  class ShadowRoot;

  /// @brief A selection's direction.
  /// @see https://w3c.github.io/selection-api/#dfn-direction
  enum class SelectionRangeDirection : uint8
  {
    /// @see https://w3c.github.io/selection-api/#dfn-directionless
    Directionless,
    /// @see https://w3c.github.io/selection-api/#dfn-forwards
    Forwards,
    /// @see https://w3c.github.io/selection-api/#dfn-backwards
    Backwards,
  };

  consteval SelectionRangeDirection MaxEnumValue(SelectionRangeDirection) noexcept
  {
    return SelectionRangeDirection::Backwards;
  }

  /// @brief A document's selection: its range (none when it's empty) and direction. The frame's selection
  /// (`FrameSelection`) shows it, and gives it a new range when the user changes it.
  /// @see https://w3c.github.io/selection-api/#dfn-selection
  /// @see https://w3c.github.io/selection-api/#selection-interface
  class Selection final : public RefCounted<Selection>
  {
    friend class SelectionAlgorithms;
    KRYS_NON_COPY_MOVABLE(Selection);

  private:
    WeakPtr<Document> _document;
    RefPtr<dom::Range> _range;
    SelectionRangeDirection _direction {SelectionRangeDirection::Directionless};
    /// @see https://w3c.github.io/selection-api/#dfn-has-scheduled-selectionchange-event
    bool _hasScheduledSelectionChangeEvent {false};

  public:
    explicit Selection(Document &document) noexcept;

    ~Selection() noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-type
    KRYS_NODISCARD DOMString Type() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-direction
    KRYS_NODISCARD DOMString Direction() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-setbaseandextent
    ExceptionOr<void> SetBaseAndExtent(Node &anchorNode, uint32 anchorOffset, Node &focusNode,
                                       uint32 focusOffset) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-setposition
    ExceptionOr<void> SetPosition(Node *node, uint32 offset = 0) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-modify
    void Modify(DOMStringView alter, DOMStringView direction, DOMStringView granularity) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-anchornode
    KRYS_NODISCARD RefPtr<Node> AnchorNode() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-anchoroffset
    KRYS_NODISCARD uint32 AnchorOffset() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-focusnode
    KRYS_NODISCARD RefPtr<Node> FocusNode() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-focusoffset
    KRYS_NODISCARD uint32 FocusOffset() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-iscollapsed
    KRYS_NODISCARD bool IsCollapsed() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-rangecount
    KRYS_NODISCARD uint32 RangeCount() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-collapse
    ExceptionOr<void> Collapse(Node *node, uint32 offset = 0) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-collapsetoend
    ExceptionOr<void> CollapseToEnd() noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-collapsetostart
    ExceptionOr<void> CollapseToStart() noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-extend
    ExceptionOr<void> Extend(Node &node, uint32 offset = 0) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-getrangeat
    KRYS_NODISCARD ExceptionOr<Ref<dom::Range>> GetRangeAt(uint32 index) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-removeallranges
    void RemoveAllRanges() noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-addrange
    void AddRange(dom::Range &liveRange) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-removerange
    ExceptionOr<void> RemoveRange(dom::Range &liveRange) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-getcomposedranges
    KRYS_NODISCARD List<Ref<dom::StaticRange>>
      GetComposedRanges(const List<Ref<ShadowRoot>> &shadowRoots = {}) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-deletefromdocument
    void DeleteFromDocument() noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-containsnode
    KRYS_NODISCARD bool ContainsNode(Node &node, bool allowPartialContainment = false) const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-selectallchildren
    ExceptionOr<void> SelectAllChildren(Node &node) noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-stringifier
    KRYS_NODISCARD DOMString ToString() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dom-selection-empty
    void Empty() noexcept;

    /// @brief The selection's range: null when it's empty.
    /// @see https://w3c.github.io/selection-api/#dfn-empty
    KRYS_NODISCARD dom::Range *AssociatedRange() const noexcept
    {
      return _range.get();
    }

    KRYS_NODISCARD SelectionRangeDirection RangeDirection() const noexcept
    {
      return _direction;
    }

    /// @brief Sets the selection's range (null to make it empty) and direction, without showing it: for the
    /// frame's selection, which already does. Schedules a `selectionchange` event if that changes its
    /// boundary points or direction (see `ScheduleSelectionChangeEventIfShown`).
    void AssociateRange(RefPtr<dom::Range> range, SelectionRangeDirection direction) noexcept;

    /// @brief Shows the range after script set its boundary points, which were @p oldStart and @p oldEnd.
    void BoundaryPointsWereSet(const dom::BoundaryPoint &oldStart, const dom::BoundaryPoint &oldEnd) noexcept;

    /// @brief Shows the range after the DOM's mutation algorithms moved its boundary points, mid-mutation.
    void BoundaryPointsWereMoved() noexcept;

  private:
    KRYS_NODISCARD web::Frame *Frame() const noexcept;

    /// @brief Sets the selection's range and direction, and shows it in the frame's selection.
    void SetRange(Ref<dom::Range> range, SelectionRangeDirection direction) noexcept;

    /// @brief Shows the range in the frame's selection.
    void ShowRange() noexcept;

    /// @brief Schedules a `selectionchange` event at the document, or at the text control whose own
    /// selection the range is.
    void ScheduleSelectionChangeEvent() noexcept;

    /// @brief Schedules a `selectionchange` event for a change to the selection's boundary points or
    /// direction, unless the range was outside the document before and after it, where nothing changed that
    /// can be seen (as in Chrome).
    void ScheduleSelectionChangeEventIfShown(const Node *oldStart) noexcept;

    /// @see https://w3c.github.io/selection-api/#dfn-anchor
    KRYS_NODISCARD const dom::BoundaryPoint &Anchor() const noexcept;

    /// @see https://w3c.github.io/selection-api/#dfn-focus
    KRYS_NODISCARD const dom::BoundaryPoint &Focus() const noexcept;

    /// @brief Whether @p node is in the document tree: its root is the document.
    KRYS_NODISCARD bool IsInDocumentTree(const Node &node) const noexcept;

    /// @brief Whether the selection has a range, with both its ends in the document tree.
    KRYS_NODISCARD bool IsRangeInDocumentTree() const noexcept;
  };
}
