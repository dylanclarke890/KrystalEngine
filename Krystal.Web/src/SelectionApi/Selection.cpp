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

#include "Krystal.Web/SelectionApi/Selection.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentType.hpp"
#include "Krystal.Web/Dom/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Dom/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/Dom/Ranges/Range.hpp"
#include "Krystal.Web/Dom/Ranges/SimpleRange.hpp"
#include "Krystal.Web/Dom/Ranges/StaticRange.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/TextIterator.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/Html/Elements/HTMLTextFormControlElement.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/SelectionApi/SelectionAlgorithms.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    using infra::StringAlgorithms;

    /// @see https://dom.spec.whatwg.org/#concept-range-bp-set (its first two steps)
    KRYS_NODISCARD ExceptionOr<void> CheckNodeOffsetPair(const Node &node, uint32 offset) noexcept
    {
      if (Is<DocumentType>(node))
      {
        return Exception(ExceptionCode::InvalidNodeTypeError);
      }
      if (offset > dom::TreeQueries::Length(node))
      {
        return Exception(ExceptionCode::IndexSizeError);
      }
      return {};
    }

    /// @brief The text control whose inner text holds @p range, if any.
    KRYS_NODISCARD HTMLTextFormControlElement *TextControlHoldingRange(const dom::Range *range) noexcept
    {
      if (!range)
      {
        return nullptr;
      }
      auto *shadowRoot = DynamicDowncast<ShadowRoot>(dom::TreeQueries::Root(*range->StartContainer()));
      return shadowRoot ? DynamicDowncast<HTMLTextFormControlElement>(shadowRoot->Host()) : nullptr;
    }

    /// @brief Whether @p a and @p b have the same boundary points (both null, too).
    KRYS_NODISCARD bool HaveSameBoundaryPoints(const dom::Range *a, const dom::Range *b) noexcept
    {
      if (!a || !b)
      {
        return a == b;
      }
      return a->StartBoundaryPoint() == b->StartBoundaryPoint()
             && a->EndBoundaryPoint() == b->EndBoundaryPoint();
    }
  }

  Selection::Selection(Document &document) noexcept : _document(CreateWeakPtr(&document))
  {
  }

  Selection::~Selection() noexcept
  {
    if (_range)
    {
      _range->DidDisassociateFromSelection();
    }
  }

  void Selection::AssociateRange(RefPtr<dom::Range> range, SelectionRangeDirection direction) noexcept
  {
    if (range == _range && direction == _direction)
    {
      return;
    }

    // A new range with the same boundary points and direction isn't a change, as in Chrome.
    bool isChange = !HaveSameBoundaryPoints(_range.get(), range.get()) || (range && direction != _direction);
    RefPtr<Node> oldStart = _range ? ShareRefPtr(_range->StartContainer()) : nullptr;
    // A change within a text control's own selection is the control's to tell of
    // (HTMLTextFormControlElement::SelectionChanged).
    auto *textControl = TextControlHoldingRange(_range.get());
    bool isTextControlChange = textControl && textControl == TextControlHoldingRange(range.get());

    if (range != _range)
    {
      if (_range)
      {
        _range->DidDisassociateFromSelection();
      }
      _range = krys::move(range);
      if (_range)
      {
        _range->DidAssociateWithSelection(*this);
      }
    }
    _direction = direction;

    if (isChange && !isTextControlChange)
    {
      ScheduleSelectionChangeEventIfShown(oldStart.get());
    }
  }

  void Selection::SetRange(Ref<dom::Range> range, SelectionRangeDirection direction) noexcept
  {
    AssociateRange(krys::move(range), direction);
    ShowRange();
  }

  void Selection::ShowRange() noexcept
  {
    if (Frame())
    {
      _document->Selection().UpdateFromAssociatedLiveRange();
    }
  }

  void Selection::ScheduleSelectionChangeEvent() noexcept
  {
    if (auto *textControl = TextControlHoldingRange(_range.get()))
    {
      SelectionAlgorithms::ScheduleSelectionChangeEvent(*textControl);
    }
    else if (_document)
    {
      SelectionAlgorithms::ScheduleSelectionChangeEvent(*_document);
    }
  }

  void Selection::ScheduleSelectionChangeEventIfShown(const Node *oldStart) noexcept
  {
    auto *document = _document.get();
    auto isShown = [document](const Node *start)
    {
      return document && start && dom::TreeQueries::IsShadowIncludingInclusiveAncestor(*document, *start);
    };
    if (isShown(oldStart) || isShown(_range ? _range->StartContainer() : nullptr))
    {
      ScheduleSelectionChangeEvent();
    }
  }

  void Selection::BoundaryPointsWereSet(const dom::BoundaryPoint &oldStart,
                                        const dom::BoundaryPoint &) noexcept
  {
    ShowRange();
    ScheduleSelectionChangeEventIfShown(oldStart.Container.get());
  }

  void Selection::BoundaryPointsWereMoved() noexcept
  {
    if (Frame())
    {
      _document->Selection().UpdateFromMovedLiveRange();
    }
    // The DOM's mutation algorithms keep a range in its tree.
    ScheduleSelectionChangeEventIfShown(_range ? _range->StartContainer() : nullptr);
  }

  web::Frame *Selection::Frame() const noexcept
  {
    auto *document = _document.get();
    return document ? document->Frame() : nullptr;
  }

  bool Selection::IsInDocumentTree(const Node &node) const noexcept
  {
    return &dom::TreeQueries::Root(node) == _document.get();
  }

  bool Selection::IsRangeInDocumentTree() const noexcept
  {
    return _range && IsInDocumentTree(*_range->StartContainer()) && IsInDocumentTree(*_range->EndContainer());
  }

  const dom::BoundaryPoint &Selection::Anchor() const noexcept
  {
    krys_debug_assert(_range);
    return _direction == SelectionRangeDirection::Forwards ? _range->StartBoundaryPoint()
                                                           : _range->EndBoundaryPoint();
  }

  const dom::BoundaryPoint &Selection::Focus() const noexcept
  {
    krys_debug_assert(_range);
    return _direction == SelectionRangeDirection::Forwards ? _range->EndBoundaryPoint()
                                                           : _range->StartBoundaryPoint();
  }

  RefPtr<Node> Selection::AnchorNode() const noexcept
  {
    if (!_range || !IsInDocumentTree(*Anchor().Container))
    {
      return nullptr;
    }
    return Anchor().Container;
  }

  uint32 Selection::AnchorOffset() const noexcept
  {
    if (!_range || !IsInDocumentTree(*Anchor().Container))
    {
      return 0;
    }
    return static_cast<uint32>(Anchor().Offset);
  }

  RefPtr<Node> Selection::FocusNode() const noexcept
  {
    if (!_range || !IsInDocumentTree(*Focus().Container))
    {
      return nullptr;
    }
    return Focus().Container;
  }

  uint32 Selection::FocusOffset() const noexcept
  {
    if (!_range || !IsInDocumentTree(*Focus().Container))
    {
      return 0;
    }
    return static_cast<uint32>(Focus().Offset);
  }

  bool Selection::IsCollapsed() const noexcept
  {
    // The anchor and focus are the same (both null for an empty selection), wherever they are.
    return !_range || _range->Collapsed();
  }

  DOMString Selection::Type() const noexcept
  {
    if (!IsRangeInDocumentTree())
    {
      return u8"None";
    }
    return _range->Collapsed() ? u8"Caret" : u8"Range";
  }

  DOMString Selection::Direction() const noexcept
  {
    if (!_range)
    {
      return u8"none";
    }
    switch (_direction)
    {
      case SelectionRangeDirection::Directionless: return u8"none";
      case SelectionRangeDirection::Forwards:      return u8"forward";
      case SelectionRangeDirection::Backwards:     return u8"backward";
    }
    krys_unreachable();
  }

  uint32 Selection::RangeCount() const noexcept
  {
    return IsRangeInDocumentTree() ? 1 : 0;
  }

  ExceptionOr<void> Selection::Collapse(Node *node, uint32 offset) noexcept
  {
    auto *frame = Frame();
    if (!frame)
    {
      return {};
    }

    // 1. If node is null, this method must behave identically as removeAllRanges() and abort these steps.
    if (!node)
    {
      RemoveAllRanges();
      return {};
    }

    // 2. If node is a DocumentType, throw an InvalidNodeTypeError exception and abort these steps.
    // 3. The method must throw an IndexSizeError exception if offset is longer than node's length and abort
    // these steps.
    if (auto result = CheckNodeOffsetPair(*node, offset); result.HasException())
    {
      return result.ReleaseException();
    }

    // 4. If document associated with this is not a shadow-including inclusive ancestor of node, abort these
    // steps.
    if (!dom::TreeQueries::IsShadowIncludingInclusiveAncestor(*frame->Document(), *node))
    {
      return {};
    }

    // 5. Otherwise, let newRange be a new range.
    // 6. Set the start the start and the end of newRange to (node, offset).
    dom::BoundaryPoint point {ShareRef(*node), offset};
    // 7. Set this's range to newRange.
    SetRange(CreateRef<dom::Range>(point, point), _direction);
    return {};
  }

  ExceptionOr<void> Selection::CollapseToEnd() noexcept
  {
    // The method must throw InvalidStateError exception if the this is empty.
    if (!_range)
    {
      return Exception(ExceptionCode::InvalidStateError);
    }

    // Otherwise, it must create a new range, set the start both its start and end to the end of this's range,
    // and then set this's range to the newly-created range.
    auto end = _range->EndBoundaryPoint();
    SetRange(CreateRef<dom::Range>(end, end), _direction);
    return {};
  }

  ExceptionOr<void> Selection::CollapseToStart() noexcept
  {
    // The method must throw InvalidStateError exception if the this is empty.
    if (!_range)
    {
      return Exception(ExceptionCode::InvalidStateError);
    }

    // Otherwise, it must create a new range, set the start both its start and end to the start of this's
    // range, and then set this's range to the newly-created range.
    auto start = _range->StartBoundaryPoint();
    SetRange(CreateRef<dom::Range>(start, start), _direction);
    return {};
  }

  void Selection::Empty() noexcept
  {
    RemoveAllRanges();
  }

  ExceptionOr<void> Selection::SetBaseAndExtent(Node &anchorNode, uint32 anchorOffset, Node &focusNode,
                                                uint32 focusOffset) noexcept
  {
    auto *frame = Frame();
    if (!frame)
    {
      return {};
    }

    // 1. If anchorOffset is longer than anchorNode's length or if focusOffset is longer than focusNode's
    // length, throw an IndexSizeError exception and abort these steps.
    // (A DocumentType throws InvalidNodeTypeError, when step 5 sets newRange's start or end to it.)
    if (auto result = CheckNodeOffsetPair(anchorNode, anchorOffset); result.HasException())
    {
      return result.ReleaseException();
    }
    if (auto result = CheckNodeOffsetPair(focusNode, focusOffset); result.HasException())
    {
      return result.ReleaseException();
    }

    // 2. If document associated with this is not a shadow-including inclusive ancestor of anchorNode or
    // focusNode, abort these steps.
    auto &document = *frame->Document();
    if (!dom::TreeQueries::IsShadowIncludingInclusiveAncestor(document, anchorNode)
        || !dom::TreeQueries::IsShadowIncludingInclusiveAncestor(document, focusNode))
    {
      return {};
    }

    // 3. Let anchor be the boundary point (anchorNode, anchorOffset) and let focus be the boundary point
    // (focusNode, focusOffset).
    dom::BoundaryPoint anchor {ShareRef(anchorNode), anchorOffset};
    dom::BoundaryPoint focus {ShareRef(focusNode), focusOffset};

    // 4. Let newRange be a new range.
    // 5. If anchor is before focus, set the start the newRange's start to anchor and its end to focus.
    // Otherwise, set the start them to focus and anchor respectively.
    // (Setting the end to a point in another tree collapses the range there: at anchor.)
    auto order = dom::TreeOrder(anchor, focus);
    Ref<dom::Range> newRange = std::is_lt(order)     ? CreateRef<dom::Range>(anchor, focus)
                               : std::is_gteq(order) ? CreateRef<dom::Range>(focus, anchor)
                                                     : CreateRef<dom::Range>(anchor, anchor);

    // 6. Set this's range to newRange.
    // 7. If focus is before anchor, set this's direction to backwards. Otherwise, set it to forwards.
    SetRange(krys::move(newRange), std::is_lt(dom::TreeOrder(focus, anchor))
                                     ? SelectionRangeDirection::Backwards
                                     : SelectionRangeDirection::Forwards);
    return {};
  }

  ExceptionOr<void> Selection::SetPosition(Node *node, uint32 offset) noexcept
  {
    return Collapse(node, offset);
  }

  void Selection::Modify(DOMStringView alterString, DOMStringView directionString,
                         DOMStringView granularityString) noexcept
  {
    // 1. If alter is not ASCII case-insensitive match with "extend" or "move", abort these steps.
    FrameSelection::Alteration alter;
    if (StringAlgorithms::ASCIICaseInsensitiveMatch(alterString, u8"extend"))
    {
      alter = FrameSelection::Alteration::Extend;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(alterString, u8"move"))
    {
      alter = FrameSelection::Alteration::Move;
    }
    else
    {
      return;
    }

    // 2. If direction is not ASCII case-insensitive match with "forward", "backward", "left", or "right",
    // abort these steps.
    SelectionDirection direction;
    if (StringAlgorithms::ASCIICaseInsensitiveMatch(directionString, u8"forward"))
    {
      direction = SelectionDirection::Forward;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(directionString, u8"backward"))
    {
      direction = SelectionDirection::Backward;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(directionString, u8"left"))
    {
      direction = SelectionDirection::Left;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(directionString, u8"right"))
    {
      direction = SelectionDirection::Right;
    }
    else
    {
      return;
    }

    // 3. If granularity is not ASCII case-insensitive match with "character", "word", "sentence", "line",
    // "paragraph", "lineboundary", "sentenceboundary", "paragraphboundary", "documentboundary", abort these
    // steps.
    TextGranularity granularity;
    if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"character"))
    {
      granularity = TextGranularity::CharacterGranularity;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"word"))
    {
      granularity = TextGranularity::WordGranularity;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"sentence"))
    {
      granularity = TextGranularity::SentenceGranularity;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"line"))
    {
      granularity = TextGranularity::LineGranularity;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"paragraph"))
    {
      granularity = TextGranularity::ParagraphGranularity;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"lineboundary"))
    {
      granularity = TextGranularity::LineBoundary;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"sentenceboundary"))
    {
      granularity = TextGranularity::SentenceBoundary;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"paragraphboundary"))
    {
      granularity = TextGranularity::ParagraphBoundary;
    }
    else if (StringAlgorithms::ASCIICaseInsensitiveMatch(granularityString, u8"documentboundary"))
    {
      granularity = TextGranularity::DocumentBoundary;
    }
    else
    {
      return;
    }

    // 4. If this selection is empty, abort these steps.
    auto *frame = Frame();
    if (!frame || !_range)
    {
      return;
    }

    // 5.-9. Let effectiveDirection be backwards (forwards for "forward", or for "right" or "left" where the
    // resolved text direction at the focus is ltr or rtl), and set this selection's direction to it.
    // (Skipped: the direction is where the focus ends up from the anchor, as in WebKit; see DIFFERENCES.md.)
    // 10. If alter is ASCII case-insensitive match with "extend", set this selection's focus to the location
    // as if the user had requested to extend selection by granularity.
    // 11. Otherwise, set this selection's focus and anchor to the location as if the user had requested to
    // move selection by granularity.
    // (The frame's selection moves them, resolving "left" and "right" by the text's direction there, and
    // gives this a new range.)
    // https://w3c.github.io/selection-api/#dfn-resolved-text-direction
    (void)frame->Document()->Selection().Modify(alter, direction, granularity);
  }

  ExceptionOr<void> Selection::Extend(Node &node, uint32 offset) noexcept
  {
    auto *frame = Frame();
    if (!frame)
    {
      return {};
    }

    // 1. If the document associated with this is not a shadow-including inclusive ancestor of node, abort
    // these steps.
    if (!dom::TreeQueries::IsShadowIncludingInclusiveAncestor(*frame->Document(), node))
    {
      return {};
    }

    // 2. If this is empty, throw an InvalidStateError exception and abort these steps.
    if (!_range)
    {
      return Exception(ExceptionCode::InvalidStateError,
                       u8"extend() requires a Range to be added to the Selection");
    }

    // (Setting newRange's start or end to (node, offset) throws as it does for a range.)
    if (auto result = CheckNodeOffsetPair(node, offset); result.HasException())
    {
      return result.ReleaseException();
    }

    // 3. Let oldAnchor and oldFocus be the this's anchor and focus, and let newFocus be the boundary point
    // (node, offset).
    auto oldAnchor = Anchor();
    dom::BoundaryPoint newFocus {ShareRef(node), offset};

    // 4. Let newRange be a new range.
    // 5. If node's root is not the same as the this's range's root, set the start newRange's start and end to
    // newFocus.
    // 6. Otherwise, if oldAnchor is before or equal to newFocus, set the start newRange's start to oldAnchor,
    // then set its end to newFocus.
    // 7. Otherwise, set the start newRange's start to newFocus, then set its end to oldAnchor.
    auto order = dom::TreeOrder(oldAnchor, newFocus);
    Ref<dom::Range> newRange =
      &dom::TreeQueries::Root(node) != &dom::TreeQueries::Root(*_range->StartContainer())
        ? CreateRef<dom::Range>(newFocus, newFocus)
      : std::is_lteq(order) ? CreateRef<dom::Range>(oldAnchor, newFocus)
                            : CreateRef<dom::Range>(newFocus, oldAnchor);

    // 8. Set this's range to newRange.
    // 9. If newFocus is before oldAnchor, set this's direction to backwards. Otherwise, set it to forwards.
    SetRange(krys::move(newRange),
             std::is_gt(order) ? SelectionRangeDirection::Backwards : SelectionRangeDirection::Forwards);
    return {};
  }

  ExceptionOr<Ref<dom::Range>> Selection::GetRangeAt(uint32 index) noexcept
  {
    // The method must throw an IndexSizeError exception if index is not 0, or if this is empty or either
    // focus or anchor is not in the document tree.
    if (index != 0 || !IsRangeInDocumentTree())
    {
      return Exception(ExceptionCode::IndexSizeError);
    }

    // Otherwise, it must return a reference to (not a copy of) this's range.
    return ShareRef(*_range);
  }

  void Selection::RemoveAllRanges() noexcept
  {
    if (auto *frame = Frame())
    {
      frame->Document()->Selection().Clear();
    }
    // The frame keeps a range it doesn't show (one script moved out of the document) when it was empty
    // already.
    AssociateRange(nullptr, _direction);
  }

  void Selection::AddRange(dom::Range &liveRange) noexcept
  {
    if (!Frame())
    {
      return;
    }

    // 1. If the root of the range's boundary points are not the document associated with this, abort these
    // steps.
    if (&dom::TreeQueries::Root(*liveRange.StartContainer()) != _document.get())
    {
      return;
    }

    // 2. If rangeCount is not 0, abort these steps.
    if (RangeCount() != 0)
    {
      return;
    }

    // 3. Set this's range to range by a strong reference (not by making a copy).
    // (Its direction is forwards, as in browsers: the specification leaves it.)
    SetRange(ShareRef(liveRange), SelectionRangeDirection::Forwards);
  }

  ExceptionOr<void> Selection::RemoveRange(dom::Range &liveRange) noexcept
  {
    // The method must make this empty by disassociating its range if this's range is range. Otherwise, it
    // must throw a NotFoundError.
    if (&liveRange != _range.get())
    {
      return Exception(ExceptionCode::NotFoundError);
    }
    RemoveAllRanges();
    return {};
  }

  List<Ref<dom::StaticRange>> Selection::GetComposedRanges(const List<Ref<ShadowRoot>> &shadowRoots) noexcept
  {
    auto *frame = Frame();
    if (!frame)
    {
      return {};
    }
    // 1. If this is empty, return an empty array.
    if (!_range)
    {
      return {};
    }

    // Whether node's root is a shadow root that isn't a shadow-including inclusive ancestor of any of
    // shadowRoots.
    auto isRescoped = [&](const Node &node)
    {
      auto *root = dom::TreeTraversal::ContainingShadowRoot(node);
      return root
             && std::ranges::none_of(
               shadowRoots, [&](const Ref<ShadowRoot> &shadowRoot)
               { return dom::TreeQueries::IsShadowIncludingInclusiveAncestor(*root, *shadowRoot); });
    };

    // 2. Otherwise, let startNode be start node of the range associated with this, and let startOffset be
    // start offset of the range.
    Ref<Node> startNode = ShareRef(*_range->StartContainer());
    auto startOffset = static_cast<uint32>(_range->StartOffset());
    // 3. While startNode is a node, startNode's root is a shadow root, and startNode's root is not a
    // shadow-including inclusive ancestor of any of options["shadowRoots"], repeat these steps:
    while (isRescoped(*startNode))
    {
      // 3a. Set startOffset to index of startNode's root's host.
      // 3b. Set startNode to startNode's root's host's parent.
      auto *host = dom::TreeTraversal::ShadowHost(*startNode);
      krys_debug_assert(host && host->ParentNode());
      startNode = ShareRef(*host->ParentNode());
      startOffset = static_cast<uint32>(dom::TreeQueries::Index(*host));
    }

    // 4. Let endNode be end node of the range associated with this, and let endOffset be end offset of the
    // range.
    Ref<Node> endNode = ShareRef(*_range->EndContainer());
    auto endOffset = static_cast<uint32>(_range->EndOffset());
    // 5. While endNode is a node, endNode's root is a shadow root, and endNode's root is not a
    // shadow-including inclusive ancestor of any of options["shadowRoots"], repeat these steps:
    while (isRescoped(*endNode))
    {
      // 5a. Set endOffset to index of endNode's root's host plus 1.
      // 5b. Set endNode to endNode's root's host's parent.
      auto *host = dom::TreeTraversal::ShadowHost(*endNode);
      krys_debug_assert(host && host->ParentNode());
      endNode = ShareRef(*host->ParentNode());
      endOffset = static_cast<uint32>(dom::TreeQueries::Index(*host) + 1);
    }

    // 6. Return an array consisting of new StaticRange whose start node is startNode, start offset is
    // startOffset, end node is endNode, and end offset is endOffset.
    auto init = dom::StaticRangeInit::Create(dom::BoundaryPoint {krys::move(startNode), startOffset},
                                             dom::BoundaryPoint {krys::move(endNode), endOffset});
    krys_debug_assert(!init.HasException());
    return {CreateRef<dom::StaticRange>(init.ReleaseValue())};
  }

  void Selection::DeleteFromDocument() noexcept
  {
    html::CEReactionsScope ceReactions;

    // The method must invoke deleteContents() on this's range if this is not empty and both focus and anchor
    // are in the document tree. Otherwise the method must do nothing.
    if (IsRangeInDocumentTree())
    {
      (void)ShareRef(*_range)->DeleteContents();
    }
  }

  bool Selection::ContainsNode(Node &node, bool allowPartial) const noexcept
  {
    // The method must return false if this is empty or if node's root is not the document associated with
    // this. (Nor is it compared with a range outside the document tree.)
    // Otherwise, if allowPartialContainment is false, the method must return true if and only if start of its
    // range is before or visually equivalent to the first boundary point in the node and end of its range is
    // after or visually equivalent to the last boundary point in the node. If allowPartialContainment is
    // true, the method must return true if and only if start of its range is before or visually equivalent to
    // the last boundary point in the node and end of its range is after or visually equivalent to the first
    // boundary point in the node.
    // (Visual equivalence isn't defined, so boundary points are compared in tree order.)
    if (!IsRangeInDocumentTree() || !IsInDocumentTree(node))
    {
      return false;
    }
    dom::SimpleRange range {_range->StartBoundaryPoint(), _range->EndBoundaryPoint()};
    return allowPartial ? Intersects(range, node) : Contains(range, node);
  }

  ExceptionOr<void> Selection::SelectAllChildren(Node &node) noexcept
  {
    auto *frame = Frame();
    if (!frame)
    {
      return {};
    }

    // 1. If node is a DocumentType, throw an InvalidNodeTypeError exception and abort these steps.
    if (Is<DocumentType>(node))
    {
      return Exception(ExceptionCode::InvalidNodeTypeError);
    }

    // 2. If node's root is not the document associated with this, abort these steps.
    if (&dom::TreeQueries::Root(node) != frame->Document())
    {
      return {};
    }

    // 3. Let newRange be a new range and childCount be the number of children of node.
    // 4. Set newRange's start to (node, 0).
    // 5. Set newRange's end to (node, childCount).
    // 6. Set this's range to newRange.
    // 7. Set this's direction to forwards.
    auto childCount = static_cast<uint32>(dom::TreeQueries::CountChildNodes(node));
    return SetBaseAndExtent(node, 0, node, childCount);
  }

  // FIXME: Copying text that isn't selectable (the needsToCopyUserSelectNoneQuirk), with quirks.
  DOMString Selection::ToString() const noexcept
  {
    if (!_range)
    {
      return {};
    }

    TextIteratorBehaviors options {TextIteratorBehavior::IgnoresUserSelectNone};
    return PlainText(dom::SimpleRange {_range->StartBoundaryPoint(), _range->EndBoundaryPoint()}, options);
  }
}
