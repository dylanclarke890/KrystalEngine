/*
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2013-2014 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Editing/Commands/CompositeEditCommand.hpp"
#include "Krystal.Web/Accessibility/AXObject.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Events/ScopedEventQueue.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/NodeAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/ContainerNode.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Commands/AppendNodeCommand.hpp"
#include "Krystal.Web/Editing/Commands/ApplyStyleCommand.hpp"
#include "Krystal.Web/Editing/Commands/DeleteFromTextNodeCommand.hpp"
#include "Krystal.Web/Editing/Commands/DeleteSelectionCommand.hpp"
#include "Krystal.Web/Editing/Commands/InsertIntoTextNodeCommand.hpp"
#include "Krystal.Web/Editing/Commands/InsertLineBreakCommand.hpp"
#include "Krystal.Web/Editing/Commands/InsertNodeBeforeCommand.hpp"
#include "Krystal.Web/Editing/Commands/InsertParagraphSeparatorCommand.hpp"
#include "Krystal.Web/Editing/Commands/InsertTextCommand.hpp"
#include "Krystal.Web/Editing/Commands/MergeIdenticalElementsCommand.hpp"
#include "Krystal.Web/Editing/Commands/RemoveNodeCommand.hpp"
#include "Krystal.Web/Editing/Commands/RemoveNodePreservingChildrenCommand.hpp"
#include "Krystal.Web/Editing/Commands/ReplaceNodeWithSpanCommand.hpp"
#include "Krystal.Web/Editing/Commands/ReplaceSelectionCommand.hpp"
#include "Krystal.Web/Editing/Commands/SetNodeAttributeCommand.hpp"
#include "Krystal.Web/Editing/Commands/SplitElementCommand.hpp"
#include "Krystal.Web/Editing/Commands/SplitTextNodeCommand.hpp"
#include "Krystal.Web/Editing/Commands/SplitTextNodeContainingElementCommand.hpp"
#include "Krystal.Web/Editing/Commands/WrapContentsInDummySpanCommand.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/EditingStyle.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Markup/Markup.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisibleUnits.hpp"
#include "Krystal.Web/Editing/TextIterator.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Interaction/DragAndDrop/DataTransfer.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLogicalOrderTraversal.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include <algorithm>
#include <utility>

namespace krys::web
{
  using dom::TreeQueries;
  using dom::TreeTraversal;

  namespace
  {
    KRYS_NODISCARD Ref<Element> CreateBreakElement(Document &document) noexcept
    {
      return CreateHTMLElement(document, u8"br");
    }

    KRYS_NODISCARD bool HasOneChild(const web::Node &node) noexcept
    {
      auto *firstChild = node.FirstChild();
      return firstChild && !firstChild->NextSibling();
    }
  }

  Ref<EditCommandComposition> EditCommandComposition::Create(Document &document,
                                                             const VisibleSelection &startingSelection,
                                                             const VisibleSelection &endingSelection,
                                                             EditAction editAction) noexcept
  {
    return CreateRef<EditCommandComposition>(document, startingSelection, endingSelection, editAction);
  }

  EditCommandComposition::EditCommandComposition(Document &document,
                                                 const VisibleSelection &startingSelection,
                                                 const VisibleSelection &endingSelection,
                                                 EditAction editAction) noexcept
      : _document(ShareRef(document)), _startingSelection(startingSelection),
        _endingSelection(endingSelection),
        _startingRootEditableElement(ShareRefPtr(startingSelection.RootEditableElement())),
        _endingRootEditableElement(ShareRefPtr(endingSelection.RootEditableElement())),
        _editAction(editAction)
  {
    _replacedText.ConfigureRangeDeletedByReapplyWithStartingSelection(startingSelection);
  }

  bool EditCommandComposition::AreRootEditabledElementsConnected() noexcept
  {
    if (_startingRootEditableElement && !_startingRootEditableElement->IsConnected())
    {
      return false;
    }

    if (_endingRootEditableElement && !_endingRootEditableElement->IsConnected())
    {
      return false;
    }

    return true;
  }

  void EditCommandComposition::Unapply(AddToUndoStack addToUndoStack) noexcept
  {
    if (!_document->Frame())
    {
      return;
    }

    if (!AreRootEditabledElementsConnected())
    {
      return;
    }

    _replacedText.CaptureTextForUnapply();

    // Changes to the document may have been made since the last editing operation that require a layout, as
    // in <rdar://problem/5658603>. Low level operations, like RemoveNodeCommand, don't require a layout
    // because the high level operations that use them perform one if one is necessary (like for the creation
    // of VisiblePositions).
    _document->UpdateLayoutIgnorePendingStylesheets();

    // The page doesn't scroll as the edit changes its size.
    auto prohibitScrollingForScope =
      _document->View() ? _document->View()->ProhibitScrollingWhileContentSizeChanges() : nullptr;
    if (addToUndoStack == AddToUndoStack::Yes && !_document->GetEditor().WillUnapplyEditing(*this))
    {
      return;
    }

    {
      // The custom element reactions of the commands' changes run once they're all made.
      html::CEReactionsScope ceReactions;
      for (size_t i = _commands.size(); i; --i)
      {
        _commands[i - 1]->DoUnapply();
      }
    }

    if (addToUndoStack == AddToUndoStack::No)
    {
      return;
    }

    _document->GetEditor().UnappliedEditing(*this);
    if (AXObjectCache::AccessibilityEnabled())
    {
      _replacedText.PostTextStateChangeNotificationForUnapply(_document->ExistingAXObjectCache());
    }
  }

  void EditCommandComposition::Unapply() noexcept
  {
    Unapply(AddToUndoStack::Yes);
  }

  void EditCommandComposition::Reapply() noexcept
  {
    if (!_document->Frame())
    {
      return;
    }

    if (!AreRootEditabledElementsConnected())
    {
      return;
    }

    _replacedText.CaptureTextForReapply();

    // Changes to the document may have been made since the last editing operation that require a layout, as
    // in <rdar://problem/5658603>. Low level operations, like RemoveNodeCommand, don't require a layout
    // because the high level operations that use them perform one if one is necessary (like for the creation
    // of VisiblePositions).
    _document->UpdateLayoutIgnorePendingStylesheets();

    auto prohibitScrollingForScope =
      _document->View() ? _document->View()->ProhibitScrollingWhileContentSizeChanges() : nullptr;
    if (!_document->GetEditor().WillReapplyEditing(*this))
    {
      return;
    }

    {
      html::CEReactionsScope ceReactions;
      for (size_t i = 0; i < _commands.size(); ++i)
      {
        RefPtr<SimpleEditCommand> command = _commands[i];
        command->DoReapply();
      }
    }

    _document->GetEditor().ReappliedEditing(*this);
    if (AXObjectCache::AccessibilityEnabled())
    {
      _replacedText.PostTextStateChangeNotificationForReapply(_document->ExistingAXObjectCache());
    }
  }

  void EditCommandComposition::Append(SimpleEditCommand *command) noexcept
  {
    _commands.push_back(ShareRefPtr(command));
  }

  void EditCommandComposition::SetStartingSelection(const VisibleSelection &selection) noexcept
  {
    _startingSelection = selection;
    _startingRootEditableElement = ShareRefPtr(selection.RootEditableElement());
    _replacedText.ConfigureRangeDeletedByReapplyWithStartingSelection(selection);
  }

  void EditCommandComposition::SetEndingSelection(const VisibleSelection &selection) noexcept
  {
    _endingSelection = selection;
    _endingRootEditableElement = ShareRefPtr(selection.RootEditableElement());
    _replacedText.ConfigureRangeDeletedByReapplyWithEndingSelection(selection);
  }

  void AccessibilityUndoReplacedText::ConfigureRangeDeletedByReapplyWithStartingSelection(
    const VisibleSelection &selection) noexcept
  {
    if (!AXObjectCache::AccessibilityEnabled() || selection.IsNone())
    {
      return;
    }
    if (_rangeDeletedByReapply.StartIndex.Value == -1 && selection.Start().IsNotNull())
    {
      _rangeDeletedByReapply.StartIndex.Value =
        IndexForVisiblePosition(VisiblePosition(selection.Start()), _rangeDeletedByReapply.StartIndex.Scope);
    }
  }

  void AccessibilityUndoReplacedText::ConfigureRangeDeletedByReapplyWithEndingSelection(
    const VisibleSelection &selection) noexcept
  {
    if (!AXObjectCache::AccessibilityEnabled() || selection.IsNone() || selection.End().IsNull())
    {
      return;
    }
    _rangeDeletedByReapply.EndIndex.Value =
      IndexForVisiblePosition(VisiblePosition(selection.End()), _rangeDeletedByReapply.EndIndex.Scope);
  }

  void
    AccessibilityUndoReplacedText::SetRangeDeletedByUnapply(const VisiblePositionIndexRange &range) noexcept
  {
    if (_rangeDeletedByUnapply.IsNull())
    {
      _rangeDeletedByUnapply = range;
    }
  }

  void AccessibilityUndoReplacedText::CaptureTextForUnapply() noexcept
  {
    if (AXObjectCache::AccessibilityEnabled())
    {
      _replacedText = TextDeletedByReapply();
    }
  }

  void AccessibilityUndoReplacedText::CaptureTextForReapply() noexcept
  {
    if (AXObjectCache::AccessibilityEnabled())
    {
      _replacedText = TextDeletedByUnapply();
    }
  }

  namespace
  {
    KRYS_NODISCARD DOMString
      StringForVisiblePositionIndexRange(const VisiblePositionIndexRange &range) noexcept
    {
      if (range.IsNull())
      {
        return {};
      }
      return AXObject::StringForVisiblePositionRange(
        {VisiblePositionForIndex(range.StartIndex.Value, range.StartIndex.Scope.get()),
         VisiblePositionForIndex(range.EndIndex.Value, range.EndIndex.Scope.get())});
    }

    /// @brief An undo or redo at @p position made @p appearedText appear and @p disappearedText disappear.
    void PostUndoRedoTextChange(AXObjectCache &cache, const VisiblePosition &position,
                                utf8_stringview appearedText, utf8_stringview disappearedText) noexcept
    {
      auto node = HighestEditableRoot(position.DeepEquivalent(), EditableType::HasEditableAXRole);
      if (!node)
      {
        return;
      }
      if (!appearedText.empty() && !disappearedText.empty())
      {
        cache.PostTextReplacementNotification(node.get(), disappearedText, appearedText, position);
      }
      else if (!appearedText.empty())
      {
        cache.PostTextStateChangeNotification(node.get(), AXTextChange::Inserted, appearedText, position);
      }
      else if (!disappearedText.empty())
      {
        cache.PostTextStateChangeNotification(node.get(), AXTextChange::Deleted, disappearedText, position);
      }
    }
  }

  DOMString AccessibilityUndoReplacedText::TextDeletedByUnapply() const noexcept
  {
    return AXObjectCache::AccessibilityEnabled() ? StringForVisiblePositionIndexRange(_rangeDeletedByUnapply)
                                                 : DOMString {};
  }

  DOMString AccessibilityUndoReplacedText::TextDeletedByReapply() const noexcept
  {
    return AXObjectCache::AccessibilityEnabled() ? StringForVisiblePositionIndexRange(_rangeDeletedByReapply)
                                                 : DOMString {};
  }

  void AccessibilityUndoReplacedText::PostTextStateChangeNotificationForUnapply(AXObjectCache *cache) noexcept
  {
    if (!cache || !AXObjectCache::AccessibilityEnabled() || _rangeDeletedByUnapply.IsNull())
    {
      return;
    }
    auto position = VisiblePositionForIndex(_rangeDeletedByUnapply.EndIndex.Value,
                                            _rangeDeletedByUnapply.EndIndex.Scope.get());
    if (position.IsNull())
    {
      return;
    }
    // The undo put back the text the edit replaced, and took away what the edit inserted.
    PostUndoRedoTextChange(*cache, position, TextDeletedByUnapply(), _replacedText);
    _replacedText = {};
  }

  void AccessibilityUndoReplacedText::PostTextStateChangeNotificationForReapply(AXObjectCache *cache) noexcept
  {
    if (!cache || !AXObjectCache::AccessibilityEnabled() || _rangeDeletedByReapply.IsNull())
    {
      return;
    }
    // The end of what the redo put back.
    auto position = VisiblePositionForIndex(_rangeDeletedByReapply.EndIndex.Value,
                                            _rangeDeletedByReapply.EndIndex.Scope.get());
    if (position.IsNull())
    {
      return;
    }
    // The redo put back the text the edit inserted, and took away what it replaced.
    PostUndoRedoTextChange(*cache, position, TextDeletedByReapply(), _replacedText);
    _replacedText = {};
  }

  utf8_string EditCommandComposition::Label() const noexcept
  {
    return utf8_string(UndoRedoLabel(_editAction));
  }

  CompositeEditCommand::CompositeEditCommand(Document &document, EditAction editingAction) noexcept
      : EditCommand(document, editingAction)
  {
  }

  CompositeEditCommand::~CompositeEditCommand() noexcept
  {
    krys_debug_assert(IsTopLevelCommand() || !_composition);
  }

  bool CompositeEditCommand::WillApplyCommand() noexcept
  {
    return GetDocument().GetEditor().WillApplyEditing(*this, TargetRangesForBindings());
  }

  void CompositeEditCommand::Apply() noexcept
  {
    if (!EndingSelection().IsContentRichlyEditable())
    {
      switch (EditingAction())
      {
        case EditAction::TypingDeleteSelection:
        case EditAction::TypingDeleteBackward:
        case EditAction::TypingDeleteForward:
        case EditAction::TypingDeleteWordBackward:
        case EditAction::TypingDeleteWordForward:
        case EditAction::TypingDeleteLineBackward:
        case EditAction::TypingDeleteLineForward:
        case EditAction::TypingDeletePendingComposition:
        case EditAction::TypingDeleteFinalComposition:
        case EditAction::TypingInsertText:
        case EditAction::TypingInsertLineBreak:
        case EditAction::TypingInsertParagraph:
        case EditAction::TypingInsertPendingComposition:
        case EditAction::TypingInsertFinalComposition:
        case EditAction::Paste:
        case EditAction::DeleteByDrag:
        case EditAction::SetInlineWritingDirection:
        case EditAction::SetBlockWritingDirection:
        case EditAction::Cut:
        case EditAction::Unspecified:
        case EditAction::Insert:
        case EditAction::InsertReplacement:
        case EditAction::InsertFromDrop:
        case EditAction::Delete:
        case EditAction::Dictation:                      break;
        default:                                         krys_debug_assert(false); return;
      }
    }
    (void)EnsureComposition();

    // Changes to the document may have been made since the last editing operation that require a layout, as
    // in <rdar://problem/5658603>. Low level operations, like RemoveNodeCommand, don't require a layout
    // because the high level operations that use them perform one if one is necessary (like for the creation
    // of VisiblePositions).
    Ref<Document> document = ShareRef(GetDocument());
    document->UpdateLayoutIgnorePendingStylesheets();

    auto prohibitScrollingForScope =
      document->View() ? document->View()->ProhibitScrollingWhileContentSizeChanges() : nullptr;
    if (!WillApplyCommand())
    {
      return;
    }

    {
      // The custom element reactions of the command's changes run once they're all made, rather than after
      // each of the DOM methods it calls, and then the events it queued are dispatched.
      dom::EventQueueScope eventQueue;
      html::CEReactionsScope ceReactions;
      DoApply();
    }

    DidApplyCommand();
    SetShouldRetainAutocorrectionIndicator(false);
  }

  void CompositeEditCommand::DidApplyCommand() noexcept
  {
    GetDocument().GetEditor().AppliedEditing(*this);
  }

  List<RefPtr<dom::StaticRange>> CompositeEditCommand::TargetRanges() const noexcept
  {
    krys_debug_assert(!IsEditingTextAreaOrTextInput());
    auto firstRange = GetDocument().Selection().Selection().FirstRange();
    if (!firstRange)
    {
      return {};
    }

    auto init = dom::StaticRangeInit::Create(firstRange->Start, firstRange->End);
    if (init.HasException())
    {
      return {};
    }
    return {CreateRef<dom::StaticRange>(init.ReleaseValue())};
  }

  List<RefPtr<dom::StaticRange>> CompositeEditCommand::TargetRangesForBindings() const noexcept
  {
    if (IsEditingTextAreaOrTextInput())
    {
      return {};
    }

    return TargetRanges();
  }

  EditCommandComposition *CompositeEditCommand::Composition() const noexcept
  {
    for (auto *command = this; command; command = command->Parent())
    {
      if (auto *composition = command->_composition.get())
      {
        krys_debug_assert(!command->Parent());
        return composition;
      }
    }
    return nullptr;
  }

  Ref<EditCommandComposition> CompositeEditCommand::EnsureComposition() noexcept
  {
    auto *command = this;
    while (auto *parent = command->Parent())
    {
      command = parent;
    }
    if (!command->_composition)
    {
      command->_composition = EditCommandComposition::Create(GetDocument(), StartingSelection(),
                                                             EndingSelection(), EditingAction());
    }
    return ShareRef(*command->_composition);
  }

  bool CompositeEditCommand::PreservesTypingStyle() const noexcept
  {
    return false;
  }

  bool CompositeEditCommand::IsTypingCommand() const noexcept
  {
    return false;
  }

  bool CompositeEditCommand::ShouldRetainAutocorrectionIndicator() const noexcept
  {
    return false;
  }

  void CompositeEditCommand::SetShouldRetainAutocorrectionIndicator(bool) noexcept
  {
  }

  RefPtr<DataTransfer> CompositeEditCommand::InputEventDataTransfer() const noexcept
  {
    return nullptr;
  }

  DOMString CompositeEditCommand::InputEventTypeName() const noexcept
  {
    return DOMString(InputTypeNameForEditingAction(EditingAction()));
  }

  bool CompositeEditCommand::IsInputMethodComposing() const noexcept
  {
    return IsInputMethodComposingForEditingAction(EditingAction());
  }

  //
  // sugary-sweet convenience functions to help create and apply edit commands in composite commands
  //
  void CompositeEditCommand::ApplyCommandToComposite(Ref<EditCommand> &&command) noexcept
  {
    command->SetParent(this);
    command->DoApply();
    if (auto *simpleCommand = DynamicDowncast<SimpleEditCommand>(*command))
    {
      command->SetParent(nullptr);
      EnsureComposition()->Append(simpleCommand);
    }
    _commands.emplace_back(krys::move(command));
  }

  void CompositeEditCommand::ApplyCommandToComposite(Ref<CompositeEditCommand> &&command,
                                                     const VisibleSelection &selection) noexcept
  {
    command->SetParent(this);
    if (selection != command->EndingSelection())
    {
      command->SetStartingSelection(selection);
      command->SetEndingSelection(selection);
    }
    command->DoApply();
    _commands.emplace_back(krys::move(command));
  }

  void CompositeEditCommand::ApplyStyle(const EditingStyle *style, EditAction editingAction) noexcept
  {
    ApplyCommandToComposite(ApplyStyleCommand::Create(GetDocument(), style, editingAction));
  }

  void CompositeEditCommand::ApplyStyle(const EditingStyle *style, const Position &start, const Position &end,
                                        EditAction editingAction, ApplyStylePropertyLevel level) noexcept
  {
    ApplyCommandToComposite(
      ApplyStyleCommand::Create(GetDocument(), style, start, end, editingAction, level));
  }

  void CompositeEditCommand::ApplyStyledElement(Element &element) noexcept
  {
    ApplyCommandToComposite(ApplyStyleCommand::Create(element, false));
  }

  void CompositeEditCommand::RemoveStyledElement(Element &element) noexcept
  {
    ApplyCommandToComposite(ApplyStyleCommand::Create(element, true));
  }

  void CompositeEditCommand::InsertParagraphSeparator(bool useDefaultParagraphElement) noexcept
  {
    ApplyCommandToComposite(
      InsertParagraphSeparatorCommand::Create(GetDocument(), useDefaultParagraphElement, EditingAction()));
  }

  void CompositeEditCommand::InsertLineBreak() noexcept
  {
    ApplyCommandToComposite(InsertLineBreakCommand::Create(GetDocument()));
  }

  bool CompositeEditCommand::IsRemovableBlock(const web::Node *node) noexcept
  {
    krys_debug_assert(node);
    // FIXME: We should support other elements that can be removed.
    if (!IsHTMLElementOfType(node, TagName::div))
    {
      return false;
    }

    auto *parentNode = node->ParentNode();
    if (!parentNode || !HasOneChild(*parentNode))
    {
      return false;
    }

    if (!Downcast<Element>(*node).HasAttributes())
    {
      return true;
    }

    return false;
  }

  bool CompositeEditCommand::InsertNodeBefore(
    web::Node &insertChild, web::Node &refChild,
    ShouldAssumeContentIsAlwaysEditable shouldAssumeContentIsAlwaysEditable) noexcept
  {
    RefPtr<ContainerNode> parent = ShareRefPtr(refChild.ParentNode());
    if (!parent || (!parent->HasEditableStyle() && RenderedStyleOf(*parent)))
    {
      return false;
    }
    ApplyCommandToComposite(InsertNodeBeforeCommand::Create(
      insertChild, refChild, shouldAssumeContentIsAlwaysEditable, EditingAction()));
    return true;
  }

  void CompositeEditCommand::InsertNodeAfter(web::Node &insertChild, web::Node &refChild) noexcept
  {
    RefPtr<ContainerNode> parent = ShareRefPtr(refChild.ParentNode());
    if (!parent)
    {
      return;
    }

    if (parent->LastChild() == &refChild)
    {
      AppendNode(insertChild, *parent);
    }
    else
    {
      krys_debug_assert(refChild.NextSibling());
      (void)InsertNodeBefore(insertChild, *refChild.NextSibling());
    }
  }

  void CompositeEditCommand::InsertNodeAt(web::Node &insertChild, const Position &editingPosition) noexcept
  {
    krys_debug_assert(IsEditablePosition(editingPosition));
    // For editing positions like [table, 0], insert before the table,
    // likewise for replaced elements, brs, etc.
    Position p = editingPosition.ParentAnchoredEquivalent();
    RefPtr<web::Node> refChild = ShareRefPtr(p.DeprecatedNode());
    int32 offset = p.DeprecatedEditingOffset();

    if (CanHaveChildrenForEditing(*refChild))
    {
      RefPtr<web::Node> child = ShareRefPtr(refChild->FirstChild());
      for (int32 i = 0; child && i < offset; i++)
      {
        child = ShareRefPtr(child->NextSibling());
      }
      if (child)
      {
        (void)InsertNodeBefore(insertChild, *child);
      }
      else
      {
        AppendNode(insertChild, Downcast<ContainerNode>(*refChild));
      }
    }
    else if (CaretMinOffset(*refChild) >= offset)
    {
      (void)InsertNodeBefore(insertChild, *refChild);
    }
    else if (auto *text = DynamicDowncast<Text>(*refChild); text && CaretMaxOffset(*refChild) > offset)
    {
      SplitTextNode(*text, static_cast<uint32>(offset));

      // Mutation events (bug 22634) from the text node insertion may have removed the refChild
      if (!refChild->IsConnected())
      {
        return;
      }
      (void)InsertNodeBefore(insertChild, *refChild);
    }
    else
    {
      InsertNodeAfter(insertChild, *refChild);
    }
  }

  void CompositeEditCommand::AppendNode(web::Node &node, ContainerNode &parent) noexcept
  {
    ApplyCommandToComposite(AppendNodeCommand::Create(parent, node, EditingAction()));
  }

  void CompositeEditCommand::RemoveChildrenInRange(web::Node &node, uint32 from, uint32 to) noexcept
  {
    List<Ref<web::Node>> children;
    auto *child = node.FirstChild();
    for (uint32 i = 0; child && i < from; ++i)
    {
      child = child->NextSibling();
    }
    for (uint32 i = from; child && i < to; i++, child = child->NextSibling())
    {
      children.push_back(ShareRef(*child));
    }

    for (auto &childToRemove : children)
    {
      RemoveNode(*childToRemove);
    }
  }

  void CompositeEditCommand::RemoveNode(
    web::Node &node, ShouldAssumeContentIsAlwaysEditable shouldAssumeContentIsAlwaysEditable) noexcept
  {
    if (!dom::TreeTraversal::NonShadowBoundaryParentNode(node))
    {
      return;
    }
    ApplyCommandToComposite(
      RemoveNodeCommand::Create(node, shouldAssumeContentIsAlwaysEditable, EditingAction()));
  }

  void CompositeEditCommand::RemoveNodePreservingChildren(
    web::Node &node, ShouldAssumeContentIsAlwaysEditable shouldAssumeContentIsAlwaysEditable) noexcept
  {
    ApplyCommandToComposite(RemoveNodePreservingChildrenCommand::Create(
      node, shouldAssumeContentIsAlwaysEditable, EditingAction()));
  }

  void CompositeEditCommand::RemoveNodeAndPruneAncestors(web::Node &node) noexcept
  {
    RefPtr<ContainerNode> parent = ShareRefPtr(node.ParentNode());
    RemoveNode(node);
    Prune(parent.get());
  }

  void CompositeEditCommand::MoveRemainingSiblingsToNewParent(web::Node *node, web::Node *pastLastNodeToMove,
                                                              Element &newParent) noexcept
  {
    List<Ref<web::Node>> nodesToRemove;
    Ref<Element> protectedNewParent = ShareRef(newParent);

    for (auto *currentNode = node; currentNode && currentNode != pastLastNodeToMove;
         currentNode = currentNode->NextSibling())
    {
      nodesToRemove.push_back(ShareRef(*currentNode));
    }

    for (auto &nodeToRemove : nodesToRemove)
    {
      RemoveNode(*nodeToRemove);
      AppendNode(*nodeToRemove, newParent);
    }
  }

  void CompositeEditCommand::UpdatePositionForNodeRemovalPreservingChildren(Position &position,
                                                                            web::Node &node) noexcept
  {
    int32 offset = (position.GetAnchorType() == Position::AnchorType::PositionIsOffsetInAnchor)
                     ? position.OffsetInContainerNode()
                     : 0;
    UpdatePositionForNodeRemoval(position, node);
    if (offset)
    {
      position.MoveToOffset(static_cast<uint32>(offset));
    }
  }

  RefPtr<Element>
    CompositeEditCommand::ReplaceElementWithSpanPreservingChildrenAndAttributes(Element &element) noexcept
  {
    // It would also be possible to implement all of ReplaceNodeWithSpanCommand
    // as a series of existing smaller edit commands.  Someone who wanted to
    // reduce the number of edit commands could do so here.
    auto command = ReplaceNodeWithSpanCommand::Create(element);
    ApplyCommandToComposite(Ref<EditCommand>(command));
    // Returning a raw pointer here is OK because the command is retained by
    // applyCommandToComposite (thus retaining the span), and the span is also
    // in the DOM tree, and thus alive whie it has a parent.
    krys_debug_assert(command->SpanElement()->IsConnected());
    return ShareRefPtr(command->SpanElement());
  }

  void CompositeEditCommand::Prune(web::Node *node) noexcept
  {
    if (auto highestNodeToRemove = HighestNodeToRemoveInPruning(node))
    {
      RemoveNode(*highestNodeToRemove);
    }
  }

  void CompositeEditCommand::SplitTextNode(Text &node, uint32 offset) noexcept
  {
    ApplyCommandToComposite(SplitTextNodeCommand::Create(node, offset));
  }

  void CompositeEditCommand::SplitElement(Element &element, web::Node &atChild) noexcept
  {
    ApplyCommandToComposite(SplitElementCommand::Create(element, atChild));
  }

  void CompositeEditCommand::MergeIdenticalElements(Element &first, Element &second) noexcept
  {
    Ref<Element> protectedFirst = ShareRef(first);
    Ref<Element> protectedSecond = ShareRef(second);
    krys_debug_assert(!dom::TreeQueries::IsDescendant(first, &second) && &second != &first);
    if (first.NextSibling() != &second)
    {
      RemoveNode(second);
      InsertNodeAfter(second, first);
    }
    ApplyCommandToComposite(MergeIdenticalElementsCommand::Create(first, second));
  }

  void CompositeEditCommand::WrapContentsInDummySpan(Element &element) noexcept
  {
    ApplyCommandToComposite(WrapContentsInDummySpanCommand::Create(element));
  }

  void CompositeEditCommand::SplitTextNodeContainingElement(Text &text, uint32 offset) noexcept
  {
    ApplyCommandToComposite(SplitTextNodeContainingElementCommand::Create(text, offset));
  }

  void CompositeEditCommand::InputText(utf8_stringview text, bool selectInsertedText) noexcept
  {
    size_t offset = 0;
    size_t length = text.size();

    RefPtr<ContainerNode> scope;
    int32 startIndex = IndexForVisiblePosition(EndingSelection().VisibleStart(), scope);

    size_t newline;
    do
    {
      newline = text.find(u8'\n', offset);
      if (newline != offset)
      {
        size_t substringLength = newline == utf8_stringview::npos ? length - offset : newline - offset;
        ApplyCommandToComposite(InsertTextCommand::Create(GetDocument(), text.substr(offset, substringLength),
                                                          AllowPasswordEcho::Yes, false));
      }
      if (newline != utf8_stringview::npos)
      {
        InsertLineBreak();
      }

      offset = newline + 1;
    } while (newline != utf8_stringview::npos && offset != length);

    if (selectInsertedText)
    {
      SetEndingSelection(
        VisibleSelection(VisiblePositionForIndex(startIndex, scope.get()),
                         VisiblePositionForIndex(startIndex + static_cast<int32>(length), scope.get())));
    }
  }

  void CompositeEditCommand::InsertTextIntoNode(Text &node, uint32 offset, utf8_stringview text,
                                                AllowPasswordEcho allowPasswordEcho) noexcept
  {
    if (!text.empty())
    {
      ApplyCommandToComposite(
        InsertIntoTextNodeCommand::Create(node, offset, text, allowPasswordEcho, EditingAction()));
    }
  }

  void CompositeEditCommand::DeleteTextFromNode(Text &node, uint32 offset, uint32 count) noexcept
  {
    ApplyCommandToComposite(DeleteFromTextNodeCommand::Create(node, offset, count, EditingAction()));
  }

  void CompositeEditCommand::ReplaceTextInNode(Text &node, uint32 offset, uint32 count,
                                               utf8_stringview replacementText,
                                               AllowPasswordEcho allowPasswordEcho) noexcept
  {
    ApplyCommandToComposite(DeleteFromTextNodeCommand::Create(node, offset, count, EditAction::Unspecified));
    if (!replacementText.empty())
    {
      ApplyCommandToComposite(
        InsertIntoTextNodeCommand::Create(node, offset, replacementText, allowPasswordEcho, EditingAction()));
    }
  }

  Position CompositeEditCommand::ReplaceSelectedTextInNode(utf8_stringview text) noexcept
  {
    Position start = EndingSelection().Start();
    Position end = EndingSelection().End();
    if (start.GetContainerNode() != end.GetContainerNode() || !Is<Text>(start.GetContainerNode())
        || ParentTabSpanNode(start.GetContainerNode()))
    {
      return Position();
    }

    RefPtr<Text> textNode = ShareRefPtr(start.ContainerText());
    auto textLength = static_cast<int32>(textNode->Length());
    if (end.OffsetInContainerNode() < start.OffsetInContainerNode()
        || start.OffsetInContainerNode() > textLength || end.OffsetInContainerNode() > textLength)
    {
      return Position();
    }
    ReplaceTextInNode(*textNode, static_cast<uint32>(start.OffsetInContainerNode()),
                      static_cast<uint32>(end.OffsetInContainerNode() - start.OffsetInContainerNode()), text);

    return Position(RefPtr<Text>(textNode),
                    static_cast<uint32>(start.OffsetInContainerNode()) + static_cast<uint32>(text.size()));
  }

  void CompositeEditCommand::ReplaceTextInNodePreservingMarkers(Text &node, uint32 offset, uint32 count,
                                                                utf8_stringview replacementText) noexcept
  {
    ReplaceTextInNode(node, offset, count, replacementText);
  }

  Position CompositeEditCommand::PositionOutsideTabSpan(const Position &position) noexcept
  {
    if (!ParentTabSpanNode(position.AnchorNode()))
    {
      return position;
    }

    switch (position.GetAnchorType())
    {
      case Position::AnchorType::PositionIsBeforeChildren:
      case Position::AnchorType::PositionIsAfterChildren:  krys_debug_assert(false); return position;
      case Position::AnchorType::PositionIsOffsetInAnchor: break;
      case Position::AnchorType::PositionIsBeforeAnchor:
        return PositionInParentBeforeNode(position.AnchorNode());
      case Position::AnchorType::PositionIsAfterAnchor:
        return PositionInParentAfterNode(position.AnchorNode());
    }

    RefPtr<Element> tabSpan = ShareRefPtr(ParentTabSpanNode(position.GetContainerNode()));

    if (position.OffsetInContainerNode() <= CaretMinOffset(*position.GetContainerNode()))
    {
      return PositionInParentBeforeNode(tabSpan.get());
    }

    if (position.OffsetInContainerNode() >= CaretMaxOffset(*position.GetContainerNode()))
    {
      return PositionInParentAfterNode(tabSpan.get());
    }

    SplitTextNodeContainingElement(Downcast<Text>(*position.GetContainerNode()),
                                   static_cast<uint32>(position.OffsetInContainerNode()));
    return PositionInParentBeforeNode(tabSpan.get());
  }

  void CompositeEditCommand::InsertNodeAtTabSpanPosition(web::Node &node, const Position &position) noexcept
  {
    // insert node before, after, or at split of tab span
    InsertNodeAt(node, PositionOutsideTabSpan(position));
  }

  namespace
  {
    KRYS_NODISCARD EditAction DeleteSelectionEditingActionForEditingAction(EditAction editingAction) noexcept
    {
      switch (editingAction)
      {
        case EditAction::Cut: return EditAction::Cut;
        default:              return EditAction::Delete;
      }
    }
  }

  void CompositeEditCommand::DeleteSelection(bool smartDelete, bool mergeBlocksAfterDelete, bool replace,
                                             bool expandForSpecialElements, bool sanitizeMarkup) noexcept
  {
    if (EndingSelection().IsRange())
    {
      ApplyCommandToComposite(DeleteSelectionCommand::Create(
        GetDocument(), smartDelete, mergeBlocksAfterDelete, replace, expandForSpecialElements, sanitizeMarkup,
        DeleteSelectionEditingActionForEditingAction(EditingAction())));
    }
  }

  void CompositeEditCommand::DeleteSelection(const VisibleSelection &selection, bool smartDelete,
                                             bool mergeBlocksAfterDelete, bool replace,
                                             bool expandForSpecialElements, bool sanitizeMarkup) noexcept
  {
    if (selection.IsRange())
    {
      ApplyCommandToComposite(DeleteSelectionCommand::Create(
        selection, smartDelete, mergeBlocksAfterDelete, replace, expandForSpecialElements, sanitizeMarkup));
    }
  }

  void CompositeEditCommand::RemoveNodeAttribute(Element &element, DOMStringAtom attribute) noexcept
  {
    SetNodeAttribute(element, krys::move(attribute), null);
  }

  void CompositeEditCommand::SetNodeAttribute(Element &element, DOMStringAtom attribute,
                                              Maybe<DOMString> value) noexcept
  {
    ApplyCommandToComposite(
      SetNodeAttributeCommand::Create(element, krys::move(attribute), krys::move(value)));
  }

  namespace
  {
    // Whether the byte at @p index is editing whitespace, or either byte of a no-break space.
    KRYS_NODISCARD bool IsEditingWhitespaceByte(utf8_stringview text, size_t index) noexcept
    {
      if (index >= text.size())
      {
        return false;
      }
      auto byte = static_cast<uint8>(text[index]);
      if (byte == 0xC2)
      {
        return index + 1 < text.size() && static_cast<uint8>(text[index + 1]) == 0xA0;
      }
      if (byte == 0xA0)
      {
        return index >= 1 && static_cast<uint8>(text[index - 1]) == 0xC2;
      }
      return DeprecatedIsEditingWhitespace(text[index]);
    }

    KRYS_NODISCARD bool ContainsOnlyDeprecatedEditingWhitespace(utf8_stringview text) noexcept
    {
      for (size_t i = 0; i < text.size(); ++i)
      {
        if (!IsEditingWhitespaceByte(text, i))
        {
          return false;
        }
      }
      return true;
    }
  }

  bool CompositeEditCommand::ShouldRebalanceLeadingWhitespaceFor(utf8_stringview text) noexcept
  {
    return ContainsOnlyDeprecatedEditingWhitespace(text);
  }

  RefPtr<Text> CompositeEditCommand::TextNodeForRebalance(const Position &position) noexcept
  {
    if (position.GetAnchorType() != Position::AnchorType::PositionIsOffsetInAnchor)
    {
      return nullptr;
    }

    RefPtr<Text> textNode = ShareRefPtr(DynamicDowncast<Text>(position.GetContainerNode()));
    if (!textNode || !textNode->Length())
    {
      return nullptr;
    }

    (void)textNode->NodeDocument().UpdateStyleIfNeeded();

    const auto *style = RenderedStyleOf(*textNode);
    if (style && !css::computed::CollapsesWhiteSpace(style->WhiteSpaceCollapse()))
    {
      return nullptr;
    }

    return textNode;
  }

  // FIXME: Doesn't go into text nodes that contribute adjacent text (siblings, cousins, etc).
  Position WhitespaceRebalance::Adjust(const Position &position) const noexcept
  {
    if (position.GetAnchorType() != Position::AnchorType::PositionIsOffsetInAnchor
        || position.GetContainerNode() != Node.get())
    {
      return position;
    }
    auto offset = static_cast<uint32>(position.OffsetInContainerNode());
    if (offset <= Offset)
    {
      return position;
    }
    if (offset >= Offset + OldText.size())
    {
      return Position(RefPtr<Text>(Node), static_cast<uint32>(offset - OldText.size() + NewText.size()));
    }

    // Within the run, to the same character: count the old run's characters before the offset, and step over
    // as many in the new one.
    auto isLeadByte = [](char8_t byte)
    {
      return (static_cast<uint8>(byte) & 0xC0) != 0x80;
    };
    auto characters = std::ranges::count_if(utf8_stringview(OldText).substr(0, offset - Offset), isLeadByte);
    uint32 newOffset = 0;
    for (; characters && newOffset < NewText.size(); --characters)
    {
      ++newOffset;
      while (newOffset < NewText.size() && !isLeadByte(NewText[newOffset]))
      {
        ++newOffset;
      }
    }
    return Position(RefPtr<Text>(Node), Offset + newOffset);
  }

  Maybe<WhitespaceRebalance> CompositeEditCommand::RebalanceWhitespaceAt(const Position &position) noexcept
  {
    auto textNode = TextNodeForRebalance(position);
    if (!textNode)
    {
      return {};
    }

    // If the rebalance is for the single offset, and neither text[offset] nor text[offset - 1] are some form
    // of whitespace, do nothing.
    int32 offset = position.DeprecatedEditingOffset();
    utf8_stringview text = textNode->Data();
    if (offset < 0 || !IsEditingWhitespaceByte(text, static_cast<size_t>(offset)))
    {
      offset--;
      if (offset < 0 || !IsEditingWhitespaceByte(text, static_cast<size_t>(offset)))
      {
        return {};
      }
    }

    return RebalanceWhitespaceOnTextSubstring(*textNode, position.OffsetInContainerNode(),
                                              position.OffsetInContainerNode());
  }

  namespace
  {
    // Whether the single-byte @p character is whitespace; the no-break space's bytes are handled whole by the
    // callers.
    KRYS_NODISCARD bool IsWhitespaceForRebalance(Text &textNode, char8_t character) noexcept
    {
      return character < 0x80 && DeprecatedIsEditingWhitespace(character)
             && (character != u8'\n' || !RenderedStyleOf(textNode)
                 || !css::computed::PreservesNewlines(RenderedStyleOf(textNode)->WhiteSpaceCollapse()));
    }

    KRYS_NODISCARD bool IsContinuationByte(const DOMString &text, size_t index) noexcept
    {
      return index < text.size() && (static_cast<uint8>(text[index]) & 0xC0) == 0x80;
    }

    // The no-break space is two bytes in UTF-8; these step over it whole so that whitespace runs end on
    // character boundaries.
    KRYS_NODISCARD size_t WhitespaceLengthBefore(Text &textNode, const DOMString &text, size_t index) noexcept
    {
      if (index >= 2 && static_cast<uint8>(text[index - 2]) == 0xC2
          && static_cast<uint8>(text[index - 1]) == 0xA0)
      {
        return 2;
      }
      return index >= 1 && IsWhitespaceForRebalance(textNode, text[index - 1]) ? 1 : 0;
    }

    KRYS_NODISCARD size_t WhitespaceLengthAt(Text &textNode, const DOMString &text, size_t index) noexcept
    {
      if (index + 1 < text.size() && static_cast<uint8>(text[index]) == 0xC2
          && static_cast<uint8>(text[index + 1]) == 0xA0)
      {
        return 2;
      }
      return index < text.size() && IsWhitespaceForRebalance(textNode, text[index]) ? 1 : 0;
    }
  }

  Maybe<WhitespaceRebalance>
    CompositeEditCommand::RebalanceWhitespaceOnTextSubstring(Text &textNode, int32 startOffset,
                                                             int32 endOffset) noexcept
  {
    DOMString text = textNode.Data();
    krys_debug_assert(!text.empty());

    // Set upstream and downstream to define the extent of the whitespace surrounding text[offset].
    // Offsets inside a character move out to its edges.
    auto upstream = static_cast<size_t>(std::max(0, startOffset));
    while (upstream && IsContinuationByte(text, upstream))
    {
      --upstream;
    }
    while (auto whitespaceLength = WhitespaceLengthBefore(textNode, text, upstream))
    {
      upstream -= whitespaceLength;
    }

    auto downstream = std::max(upstream, static_cast<size_t>(std::max(0, endOffset)));
    while (IsContinuationByte(text, downstream))
    {
      ++downstream;
    }
    while (auto whitespaceLength = WhitespaceLengthAt(textNode, text, downstream))
    {
      downstream += whitespaceLength;
    }

    size_t length = downstream - upstream;
    if (!length)
    {
      return {};
    }

    VisiblePosition visibleUpstreamPos(Position(ShareRefPtr(&textNode), static_cast<uint32>(upstream)));
    VisiblePosition visibleDownstreamPos(Position(ShareRefPtr(&textNode), static_cast<uint32>(downstream)));

    utf8_stringview string = utf8_stringview(text).substr(upstream, length);
    // FIXME: Because of the problem mentioned at the top of this function, we must also use nbsps at the
    // start/end of the string because this function doesn't get all surrounding whitespace, just the
    // whitespace in the current text node.
    auto *nextSiblingTextNode = DynamicDowncast<Text>(textNode.NextSibling());
    const bool nextSiblingIsTextNodeWithoutLeadingSpace =
      nextSiblingTextNode && !nextSiblingTextNode->Data().empty()
      && !IsEditingWhitespaceByte(nextSiblingTextNode->Data(), 0);
    auto rebalancedString =
      StringWithRebalancedWhitespace(string, IsStartOfParagraph(visibleUpstreamPos) || !upstream,
                                     (IsEndOfParagraph(visibleDownstreamPos) || downstream == text.size())
                                       && !nextSiblingIsTextNodeWithoutLeadingSpace);

    if (string == rebalancedString)
    {
      return {};
    }
    WhitespaceRebalance rebalance {ShareRefPtr(&textNode), static_cast<uint32>(upstream), utf8_string(string),
                                   utf8_string(rebalancedString)};
    ReplaceTextInNodePreservingMarkers(textNode, static_cast<uint32>(upstream), static_cast<uint32>(length),
                                       rebalancedString);
    return rebalance;
  }

  void CompositeEditCommand::PrepareWhitespaceAtPositionForSplit(Position &position) noexcept
  {
    if (!IsRichlyEditablePosition(position))
    {
      return;
    }

    auto *textNode = DynamicDowncast<Text>(position.DeprecatedNode());
    if (!textNode || !textNode->Length())
    {
      return;
    }

    if (const auto *style = RenderedStyleOf(*textNode);
        style && !css::computed::CollapsesWhiteSpace(style->WhiteSpaceCollapse()))
    {
      return;
    }

    // Delete collapsed whitespace so that inserting nbsps doesn't uncollapse it.
    Position upstreamPos = position.Upstream();
    DeleteInsignificantText(upstreamPos, position.Downstream());
    position = upstreamPos.Downstream();

    VisiblePosition visiblePos(position);
    VisiblePosition previousVisiblePos(visiblePos.Previous());
    // The later one first, so that it's still where it was.
    (void)ReplaceCollapsibleWhitespaceWithNonBreakingSpaceIfNeeded(visiblePos);
    auto replaced = ReplaceCollapsibleWhitespaceWithNonBreakingSpaceIfNeeded(previousVisiblePos);
    if (replaced.IsNotNull())
    {
      position = MovedPastNonBreakingSpace(position, *replaced.ContainerText(),
                                           static_cast<uint32>(replaced.OffsetInContainerNode()));
    }
  }

  Position CompositeEditCommand::MovedPastNonBreakingSpace(const Position &position, Text &text,
                                                           uint32 offset) noexcept
  {
    if (position.IsNull() || position.DeprecatedNode() != &text
        || position.DeprecatedEditingOffset() <= static_cast<int32>(offset))
    {
      return position;
    }
    auto longerBy = static_cast<uint32>(NonBreakingSpaceString().size()) - 1;
    return CreateContainerOffsetPosition(ShareRefPtr<web::Node>(&text),
                                         static_cast<uint32>(position.DeprecatedEditingOffset()) + longerBy);
  }

  Position CompositeEditCommand::ReplaceCollapsibleWhitespaceWithNonBreakingSpaceIfNeeded(
    const VisiblePosition &visiblePosition) noexcept
  {
    if (!DeprecatedIsCollapsibleWhitespace(visiblePosition.CharacterAfter()))
    {
      return {};
    }

    Position pos = visiblePosition.DeepEquivalent().Downstream();
    if (!pos.GetContainerNode() || !Is<Text>(*pos.GetContainerNode())
        || IsHTMLElementOfType(pos.DeprecatedNode(), TagName::br))
    {
      return {};
    }
    ReplaceTextInNodePreservingMarkers(*pos.ContainerText(), static_cast<uint32>(pos.OffsetInContainerNode()),
                                       1, NonBreakingSpaceString());
    return pos;
  }

  void CompositeEditCommand::RebalanceWhitespace() noexcept
  {
    VisibleSelection selection = EndingSelection();
    if (selection.IsNone())
    {
      return;
    }

    auto rebalance = RebalanceWhitespaceAt(selection.Start());
    if (selection.IsRange())
    {
      (void)RebalanceWhitespaceAt(rebalance ? rebalance->Adjust(selection.End()) : selection.End());
    }
  }

  void CompositeEditCommand::DeleteInsignificantText(Text &textNode, uint32 start, uint32 end) noexcept
  {
    if (start >= end)
    {
      return;
    }

    (void)GetDocument().UpdateLayout();

    bool wholeTextNodeIsEmpty = false;
    Maybe<DOMString> string;
    auto determineRemovalMode = [&]
    {
      if (!RenderedStyleOf(textNode))
      {
        return;
      }
      auto runs = RenderedTextOf(textNode).Runs;
      if (runs.empty())
      {
        wholeTextNodeIsEmpty = true;
        return;
      }
      auto length = static_cast<uint32>(textNode.Length());
      if (start >= length || end > length)
      {
        return;
      }

      // What's in the gaps before each run and after the last doesn't show.
      auto kept = DOMString {};
      auto text = utf8_stringview(textNode.Data());
      for (const auto &run : runs)
      {
        auto from = std::clamp(run.Start, start, end);
        kept.append(text.substr(from, std::clamp(run.End, start, end) - from));
      }
      if (kept.size() < end - start)
      {
        string = krys::move(kept);
      }
    };
    determineRemovalMode();

    if (wholeTextNodeIsEmpty)
    {
      RemoveNode(textNode);
      return;
    }

    if (string)
    {
      // Replace the text between start and end with our pruned version.
      if (!string->empty())
      {
        ReplaceTextInNode(textNode, start, end - start, *string);
      }
      else
      {
        // Assert that we are not going to delete all of the text in the node.
        // If we were, that should have been done above with the call to
        // removeNode and return.
        krys_debug_assert(start > 0 || end - start < textNode.Length());
        DeleteTextFromNode(textNode, start, end - start);
      }
    }
  }

  void CompositeEditCommand::DeleteInsignificantText(const Position &start, const Position &end) noexcept
  {
    if (!(start < end))
    {
      return;
    }

    List<Ref<Text>> nodes;
    for (auto *node = start.DeprecatedNode(); node; node = TreeQueries::Next(*node))
    {
      if (auto *textNode = DynamicDowncast<Text>(*node))
      {
        nodes.push_back(ShareRef(*textNode));
      }
      if (node == end.DeprecatedNode())
      {
        break;
      }
    }

    for (auto &textNode : nodes)
    {
      int32 startOffset = textNode.get() == start.DeprecatedNode() ? start.DeprecatedEditingOffset() : 0;
      int32 endOffset = textNode.get() == end.DeprecatedNode() ? end.DeprecatedEditingOffset()
                                                               : static_cast<int32>(textNode->Length());
      DeleteInsignificantText(*textNode, static_cast<uint32>(startOffset), static_cast<uint32>(endOffset));
    }
    if (!nodes.empty())
    {
      // Callers expect render tree to be in sync.
      (void)GetDocument().UpdateLayoutIgnorePendingStylesheets();
    }
  }

  void CompositeEditCommand::DeleteInsignificantTextDownstream(const Position &position) noexcept
  {
    DeleteInsignificantText(position, VisiblePosition(position).Next().DeepEquivalent().Downstream());
  }

  RefPtr<Element> CompositeEditCommand::AppendBlockPlaceholder(Element &container) noexcept
  {
    (void)GetDocument().UpdateLayoutIgnorePendingStylesheets();

    // Should check isBlockFlow || isInlineFlow when deletion improves. See 4244964.
    if (!RenderedStyleOf(container))
    {
      return nullptr;
    }

    auto placeholder = CreateBlockPlaceholderElement(GetDocument());
    AppendNode(*placeholder, container);
    return placeholder;
  }

  RefPtr<web::Node> CompositeEditCommand::InsertBlockPlaceholder(const Position &position) noexcept
  {
    if (position.IsNull())
    {
      return nullptr;
    }

    // Should assert isBlockFlow || isInlineFlow when deletion improves.  See 4244964.
    krys_debug_assert(RenderedStyleOf(*position.DeprecatedNode()));

    auto placeholder = CreateBlockPlaceholderElement(GetDocument());
    InsertNodeAt(*placeholder, position);
    return placeholder;
  }

  RefPtr<web::Node> CompositeEditCommand::AddBlockPlaceholderIfNeeded(Element *container) noexcept
  {
    if (!container)
    {
      return nullptr;
    }

    (void)GetDocument().UpdateLayoutIgnorePendingStylesheets();

    if (!IsRenderedAsBlockContainer(*container))
    {
      return nullptr;
    }

    // Append the placeholder to make sure it follows any unrendered blocks.
    if (HasRenderedHeight(*container)
        && (!IsRenderedAsListItem(*container) || HasRenderedChildren(*container)))
    {
      return nullptr;
    }

    return AppendBlockPlaceholder(*container);
  }

  // Assumes that the position is at a placeholder and does the removal without much checking.
  void CompositeEditCommand::RemovePlaceholderAt(const Position &position) noexcept
  {
    krys_debug_assert(LineBreakExistsAtPosition(position));

    // We are certain that the position is at a line break, but it may be a br or a preserved newline.
    RefPtr<web::Node> anchorNode = ShareRefPtr(position.AnchorNode());
    if (IsHTMLElementOfType(anchorNode.get(), TagName::br))
    {
      RemoveNode(*anchorNode);
      return;
    }

    DeleteTextFromNode(Downcast<Text>(*anchorNode), static_cast<uint32>(position.OffsetInContainerNode()), 1);
  }

  Ref<Element> CompositeEditCommand::InsertNewDefaultParagraphElementAt(const Position &position) noexcept
  {
    auto &document = GetDocument();
    auto paragraphElement = CreateDefaultParagraphElement(document);
    (void)paragraphElement->AppendChild(*CreateBreakElement(document));
    InsertNodeAt(*paragraphElement, position);
    return paragraphElement;
  }

  // If the paragraph is not entirely within it's own block, create one and move the paragraph into
  // it, and return that block.  Otherwise return 0.
  RefPtr<web::Node>
    CompositeEditCommand::MoveParagraphContentsToNewBlockIfNecessary(const Position &position) noexcept
  {
    if (position.IsNull())
    {
      return nullptr;
    }

    (void)GetDocument().UpdateLayoutIgnorePendingStylesheets();

    // It's strange that this function is responsible for verifying that pos has not been invalidated
    // by an earlier call to this function.  The caller, applyBlockStyle, should do this.
    VisiblePosition visiblePos(position);
    VisiblePosition visibleParagraphStart(StartOfParagraph(visiblePos));
    VisiblePosition visibleParagraphEnd = EndOfParagraph(visiblePos);
    if (visibleParagraphStart.IsNull() || visibleParagraphEnd.IsNull())
    {
      return nullptr;
    }

    VisiblePosition next = visibleParagraphEnd.Next();
    VisiblePosition visibleEnd = next.IsNotNull() ? next : visibleParagraphEnd;

    Position upstreamStart = visibleParagraphStart.DeepEquivalent().Upstream();
    Position upstreamEnd = visibleEnd.DeepEquivalent().Upstream();

    // If there are no VisiblePositions in the same block as pos then
    // upstreamStart will be outside the paragraph
    if (position < upstreamStart)
    {
      return nullptr;
    }

    // Perform some checks to see if we need to perform work in this function.
    if (upstreamStart.DeprecatedNode() && IsBlock(*upstreamStart.DeprecatedNode()))
    {
      // If the block is the root editable element, always move content to a new block,
      // since it is illegal to modify attributes on the root editable element for editing.
      if (upstreamStart.DeprecatedNode() == EditableRootForPosition(upstreamStart))
      {
        // If the block is the root editable element and it contains no visible content, create a new
        // block but don't try and move content into it, since there's nothing for moveParagraphs to move.
        if (!HasRenderedContent(*upstreamStart.DeprecatedNode()))
        {
          return InsertNewDefaultParagraphElementAt(upstreamStart);
        }
      }
      else if (upstreamEnd.DeprecatedNode() && IsBlock(*upstreamEnd.DeprecatedNode()))
      {
        if (!dom::TreeQueries::IsDescendant(*upstreamEnd.DeprecatedNode(), upstreamStart.DeprecatedNode()))
        {
          // If the paragraph end is a descendant of paragraph start, then we need to run
          // the rest of this function. If not, we can bail here.
          return nullptr;
        }
      }
      else if (upstreamStart.DeprecatedNode() != EnclosingBlock(ShareRefPtr(upstreamEnd.DeprecatedNode())))
      {
        // The visibleEnd. If it is an ancestor of the paragraph start, then
        // we can bail as we have a full block to work with.
        if (dom::TreeQueries::IsDescendant(*upstreamStart.DeprecatedNode(),
                                           EnclosingBlock(ShareRefPtr(upstreamEnd.DeprecatedNode())).get()))
        {
          return nullptr;
        }
      }
      else if (IsEndOfEditableOrNonEditableContent(visibleEnd))
      {
        // At the end of the editable region. We can bail here as well.
        return nullptr;
      }
    }

    // If upstreamStart is not editable, then we can bail here.
    if (!IsEditablePosition(upstreamStart))
    {
      return nullptr;
    }
    auto newBlock = InsertNewDefaultParagraphElementAt(upstreamStart);

    bool endWasBr = IsHTMLElementOfType(visibleParagraphEnd.DeepEquivalent().DeprecatedNode(), TagName::br);

    MoveParagraphs(visibleParagraphStart, visibleParagraphEnd,
                   VisiblePosition(FirstPositionInNode(newBlock.get())));

    if (newBlock->LastChild() && IsHTMLElementOfType(newBlock->LastChild(), TagName::br) && !endWasBr)
    {
      RemoveNode(*newBlock->LastChild());
    }

    return newBlock;
  }

  void CompositeEditCommand::PushAnchorElementDown(Element &anchorElement) noexcept
  {
    SetEndingSelection(VisibleSelection::SelectionFromContentsOfNode(&anchorElement));
    ApplyStyledElement(anchorElement);
    // Clones of anchorElement have been pushed down, now remove it.
    if (anchorElement.IsConnected())
    {
      RemoveNodePreservingChildren(anchorElement);
    }
  }

  // Clone the paragraph between start and end under blockElement,
  // preserving the hierarchy up to outerNode.

  void CompositeEditCommand::CloneParagraphUnderNewElement(const Position &start, const Position &end,
                                                           web::Node *passedOuterNode,
                                                           Element *blockElement) noexcept
  {
    krys_debug_assert(start <= end);

    auto cloneNode = [&](web::Node &node, bool deep) -> Ref<web::Node>
    {
      auto clone = dom::NodeAlgorithms::CloneNode(node, &GetDocument(), deep);
      krys_debug_assert(!clone.HasException());
      return clone.ReleaseValue();
    };

    // First we clone the outerNode
    RefPtr<web::Node> lastNode;
    RefPtr<web::Node> outerNode = ShareRefPtr(passedOuterNode);

    if (outerNode->IsRootEditableElement())
    {
      lastNode = ShareRefPtr(blockElement);
    }
    else
    {
      lastNode = cloneNode(*outerNode, IsRenderedTable(outerNode.get()));
      AppendNode(*lastNode, *blockElement);
    }

    if (start.DeprecatedNode() != outerNode && Is<Element>(*lastNode)
        && dom::TreeQueries::IsDescendant(*start.AnchorNode(), outerNode.get()))
    {
      List<RefPtr<web::Node>> ancestors;

      // Insert each node from innerNode to outerNode (excluded) in a list.
      for (auto *n = start.DeprecatedNode(); n && n != outerNode; n = n->ParentNode())
      {
        ancestors.push_back(ShareRefPtr(n));
      }

      // Clone every node between start.deprecatedNode() and outerBlock.

      for (size_t i = ancestors.size(); i != 0; --i)
      {
        auto item = std::exchange(ancestors[i - 1], nullptr);
        auto child = cloneNode(*item, IsRenderedTable(item.get()));
        AppendNode(*child, Downcast<Element>(*lastNode));
        lastNode = krys::move(child);
      }
    }

    if (!start.DeprecatedNode()->IsConnected() || !end.DeprecatedNode()->IsConnected())
    {
      return;
    }

    // Handle the case of paragraphs with more than one node,
    // cloning all the siblings until end.deprecatedNode() is reached.

    if (start.DeprecatedNode() != end.DeprecatedNode()
        && !dom::TreeQueries::IsDescendant(*start.DeprecatedNode(), end.DeprecatedNode()))
    {
      // If end is not a descendant of outerNode we need to
      // find the first common ancestor to increase the scope
      // of our nextSibling traversal.
      while (!dom::TreeQueries::IsDescendant(*end.DeprecatedNode(), outerNode.get())
             && outerNode->ParentNode())
      {
        outerNode = ShareRefPtr(outerNode->ParentNode());
      }

      RefPtr<web::Node> startNode = ShareRefPtr(start.DeprecatedNode());
      for (RefPtr<web::Node> node =
             ShareRefPtr(TreeTraversal::NextSkippingChildren(*startNode, outerNode.get()));
           node; node = ShareRefPtr(TreeTraversal::NextSkippingChildren(*node, outerNode.get())))
      {
        // Move lastNode up in the tree as much as node was moved up in the
        // tree by NodeTraversal::nextSkippingChildren, so that the relative depth between
        // node and the original start node is maintained in the clone.
        while (startNode->ParentNode() && lastNode->ParentNode()
               && startNode->ParentNode() != node->ParentNode())
        {
          startNode = ShareRefPtr(startNode->ParentNode());
          lastNode = ShareRefPtr(lastNode->ParentNode());
        }

        auto clonedNode = cloneNode(*node, true);
        InsertNodeAfter(*clonedNode, *lastNode);
        lastNode = krys::move(clonedNode);
        if (node == end.DeprecatedNode() || dom::TreeQueries::IsDescendant(*end.DeprecatedNode(), *node))
        {
          break;
        }
      }
    }
  }

  // There are bugs in deletion when it removes a fully selected table/list.
  // It expands and removes the entire table/list, but will let content
  // before and after the table/list collapse onto one line.
  // Deleting a paragraph will leave a placeholder. Remove it (and prune
  // empty or unrendered parents).

  void CompositeEditCommand::CleanupAfterDeletion(const VisiblePosition &destination) noexcept
  {
    VisiblePosition caretAfterDelete = EndingSelection().VisibleStart();
    if (caretAfterDelete != destination && IsStartOfParagraph(caretAfterDelete)
        && IsEndOfParagraph(caretAfterDelete))
    {
      // Note: We want the rightmost candidate.
      Position position = caretAfterDelete.DeepEquivalent().Downstream();
      RefPtr<web::Node> node = ShareRefPtr(position.DeprecatedNode());
      krys_debug_assert(node);
      // Normally deletion will leave a br as a placeholder.
      if (IsHTMLElementOfType(node.get(), TagName::br))
      {
        RemoveNodeAndPruneAncestors(*node);
      }
      // If the selection to move was empty and in an empty block that
      // doesn't require a placeholder to prop itself open (like a bordered
      // div or an li), remove it during the move (the list removal code
      // expects this behavior).
      else if (IsBlock(*node))
      {
        // If caret position after deletion and destination position coincides,
        // node should not be removed.
        if (!position.RendersInDifferentPosition(destination.DeepEquivalent()))
        {
          Prune(node.get());
          return;
        }
        RemoveNodeAndPruneAncestors(*node);
      }
      else if (LineBreakExistsAtPosition(position))
      {
        // There is a preserved '\n' at caretAfterDelete.
        // We can safely assume this is a text node.
        auto &textNode = Downcast<Text>(*node);
        if (textNode.Length() == 1)
        {
          RemoveNodeAndPruneAncestors(textNode);
        }
        else
        {
          DeleteTextFromNode(textNode, static_cast<uint32>(position.DeprecatedEditingOffset()), 1);
        }
      }
    }
  }

  // This is a version of moveParagraph that preserves style by keeping the original markup
  // It is currently used only by IndentOutdentCommand but it is meant to be used in the
  // future by several other commands such as InsertList and the align commands.
  // The blockElement parameter is the element to move the paragraph to,
  // outerNode is the top element of the paragraph hierarchy.

  void CompositeEditCommand::MoveParagraphWithClones(const VisiblePosition &startOfParagraphToMove,
                                                     const VisiblePosition &endOfParagraphToMove,
                                                     Element *blockElement, web::Node *outerNode) noexcept
  {
    if (startOfParagraphToMove.IsNull() || endOfParagraphToMove.IsNull())
    {
      return;
    }

    krys_debug_assert(outerNode);
    krys_debug_assert(blockElement);

    VisiblePosition beforeParagraph = startOfParagraphToMove.Previous();
    VisiblePosition afterParagraph(endOfParagraphToMove.Next());

    // We upstream() the end and downstream() the start so that we don't include collapsed whitespace in the
    // move. When we paste a fragment, spaces after the end and before the start are treated as though they
    // were rendered.
    Position start = startOfParagraphToMove.DeepEquivalent().Downstream();
    Position end = startOfParagraphToMove == endOfParagraphToMove
                     ? start
                     : endOfParagraphToMove.DeepEquivalent().Upstream();

    CloneParagraphUnderNewElement(start, end, outerNode, blockElement);

    SetEndingSelection(VisibleSelection(start, end));
    DeleteSelection(false, false, false, false);

    // There are bugs in deletion when it removes a fully selected table/list.
    // It expands and removes the entire table/list, but will let content
    // before and after the table/list collapse onto one line.

    CleanupAfterDeletion();

    // Add a br if pruning an empty block level element caused a collapse.  For example:
    // foo^
    // <div>bar</div>
    // baz
    // Imagine moving 'bar' to ^.  'bar' will be deleted and its div pruned.  That would
    // cause 'baz' to collapse onto the line with 'foobar' unless we insert a br.
    // Must recononicalize these two VisiblePositions after the pruning above.
    beforeParagraph = VisiblePosition(beforeParagraph.DeepEquivalent());
    afterParagraph = VisiblePosition(afterParagraph.DeepEquivalent());

    if (beforeParagraph.IsNotNull() && !IsRenderedTable(beforeParagraph.DeepEquivalent().DeprecatedNode())
        && ((!IsEndOfParagraph(beforeParagraph) && !IsStartOfParagraph(beforeParagraph))
            || beforeParagraph == afterParagraph)
        && IsEditablePosition(beforeParagraph.DeepEquivalent()))
    {
      // FIXME: Trim text between beforeParagraph and afterParagraph if they aren't equal.
      InsertNodeAt(*CreateBreakElement(GetDocument()), beforeParagraph.DeepEquivalent());
    }
  }

  // This moves a paragraph preserving its style.
  void CompositeEditCommand::MoveParagraph(const VisiblePosition &startOfParagraphToMove,
                                           const VisiblePosition &endOfParagraphToMove,
                                           const VisiblePosition &destination, bool preserveSelection,
                                           bool preserveStyle) noexcept
  {
    krys_debug_assert(IsStartOfParagraph(startOfParagraphToMove));
    krys_debug_assert(IsEndOfParagraph(endOfParagraphToMove));
    MoveParagraphs(startOfParagraphToMove, endOfParagraphToMove, destination, preserveSelection,
                   preserveStyle);
  }

  // (There's no spelling and grammar to clear and mark on the moved paragraph; see DIFFERENCES.md.)
  void CompositeEditCommand::MoveParagraphs(const VisiblePosition &startOfParagraphToMove,
                                            const VisiblePosition &endOfParagraphToMove,
                                            const VisiblePosition &passedDestination, bool preserveSelection,
                                            bool preserveStyle) noexcept
  {
    if (passedDestination.IsNull() || startOfParagraphToMove == passedDestination)
    {
      return;
    }

    krys_debug_assert((startOfParagraphToMove.IsNull() && endOfParagraphToMove.IsNull())
                      || !endOfParagraphToMove.IsNull());

    VisiblePosition destination = passedDestination;

    Maybe<uint64> startIndex;
    Maybe<uint64> endIndex;
    auto originalDirectionality = EndingSelection().GetDirectionality();
    constexpr TextIteratorBehaviors behaviors {
      TextIteratorBehavior::EmitsCharactersBetweenAllVisiblePositions};
    if (preserveSelection && !EndingSelection().IsNone())
    {
      auto visibleStart = EndingSelection().VisibleStart();
      auto visibleEnd = EndingSelection().VisibleEnd();
      if (visibleStart <= endOfParagraphToMove && visibleEnd >= startOfParagraphToMove)
      {
        startIndex = 0;
        if (visibleStart >= startOfParagraphToMove)
        {
          if (auto rangeToSelectionStart =
                CreateSimpleRange(VisiblePositionRange {startOfParagraphToMove, visibleStart}))
          {
            startIndex = CharacterCount(*rangeToSelectionStart, behaviors);
          }
        }
        endIndex = 0;
        if (visibleEnd <= endOfParagraphToMove)
        {
          if (auto rangeToSelectionEnd =
                CreateSimpleRange(VisiblePositionRange {startOfParagraphToMove, visibleEnd}))
          {
            endIndex = CharacterCount(*rangeToSelectionEnd, behaviors);
          }
        }
      }
    }

    auto beforeParagraph =
      startOfParagraphToMove.Previous(EditingBoundaryCrossingRule::CannotCrossEditingBoundary);
    auto afterParagraph = endOfParagraphToMove.Next(EditingBoundaryCrossingRule::CannotCrossEditingBoundary);

    // We upstream() the end and downstream() the start so that we don't include collapsed whitespace in the
    // move. When we paste a fragment, spaces after the end and before the start are treated as though they
    // were rendered.
    VisiblePosition start = startOfParagraphToMove.DeepEquivalent().Downstream();
    VisiblePosition end = endOfParagraphToMove.DeepEquivalent().Upstream();

    if (start.IsNull() || end.IsNull())
    {
      return;
    }

    Ref<Document> document = ShareRef(GetDocument());
    // FIXME: Serializing and re-parsing is an inefficient way to preserve style.
    RefPtr<DocumentFragment> fragment;
    if (startOfParagraphToMove != endOfParagraphToMove)
    {
      fragment = CreateFragmentFromMarkup(
        *document,
        SerializePreservingVisualAppearance(*CreateSimpleRange(VisiblePositionRange {start, end}), nullptr,
                                            AnnotateForInterchange::No, ConvertBlocksToInlines::Yes),
        {});
    }

    // A non-empty paragraph's style is moved when we copy and move it.  We don't move
    // anything if we're given an empty paragraph, but an empty paragraph can have style
    // too, <div><b><br></b></div> for example.  Save it so that we can preserve it later.
    RefPtr<EditingStyle> styleInEmptyParagraph;
    if (startOfParagraphToMove == endOfParagraphToMove && preserveStyle)
    {
      styleInEmptyParagraph = EditingStyle::Create(startOfParagraphToMove.DeepEquivalent());
      styleInEmptyParagraph->MergeTypingStyle(*document);
      // The moved paragraph should assume the block style of the destination.
      styleInEmptyParagraph->RemoveBlockProperties();
    }

    // FIXME (5098931): We should add a new insert action "WebViewInsertActionMoved" and call
    // shouldInsertFragment here.

    SetEndingSelection(VisibleSelection(start, end));

    auto downstreamDestination = destination.DeepEquivalent().Downstream();

    DeleteSelection(false, false, false, false);

    if (destination.IsOrphan())
    {
      destination = VisiblePosition {downstreamDestination};
    }

    krys_debug_assert(!destination.DeepEquivalent().IsOrphan());
    CleanupAfterDeletion(destination);

    // FIXME (Bug 211793): We should redesign cleanupAfterDeletion or find another destination when it is
    // removed.
    if (destination.DeepEquivalent().IsOrphan()
        || VisibleSelection(destination, originalDirectionality).IsNone())
    {
      return;
    }

    // Add a br if pruning an empty block level element caused a collapse. For example:
    // foo^
    // <div>bar</div>
    // baz
    // Imagine moving 'bar' to ^. 'bar' will be deleted and its div pruned. That would
    // cause 'baz' to collapse onto the line with 'foobar' unless we insert a br.
    // Must recononicalize these two VisiblePositions after the pruning above.
    beforeParagraph = VisiblePosition(beforeParagraph.DeepEquivalent());
    afterParagraph = VisiblePosition(afterParagraph.DeepEquivalent());
    if (beforeParagraph.IsNotNull()
        && ((!IsStartOfParagraph(beforeParagraph) && !IsEndOfParagraph(beforeParagraph))
            || beforeParagraph == afterParagraph))
    {
      // FIXME: Trim text between beforeParagraph and afterParagraph if they aren't equal.
      InsertNodeAt(*CreateBreakElement(*document), beforeParagraph.DeepEquivalent());
      // Need an updateLayout here in case inserting the br has split a text node.
      (void)document->UpdateLayoutIgnorePendingStylesheets();
    }

    RefPtr<ContainerNode> editableRoot = ShareRefPtr(destination.RootEditableElement());
    if (!editableRoot)
    {
      editableRoot = document;
    }

    auto destinationIndex = CharacterCount(
      {dom::BoundaryPoint(ShareRef(*editableRoot), 0), *CreateBoundaryPoint(destination)}, behaviors);

    SetEndingSelection(VisibleSelection(destination, originalDirectionality));
    krys_debug_assert(EndingSelection().IsCaretOrRange());
    EnumSet<ReplaceSelectionCommand::CommandOption> options {
      ReplaceSelectionCommand::CommandOption::SelectReplacement,
      ReplaceSelectionCommand::CommandOption::MovingParagraph};
    if (!preserveStyle)
    {
      options.Add(ReplaceSelectionCommand::CommandOption::MatchStyle);
    }
    ApplyCommandToComposite(ReplaceSelectionCommand::Create(*document, krys::move(fragment), options));

    // If the selection is in an empty paragraph, restore styles from the old empty paragraph to the new empty
    // paragraph.
    bool selectionIsEmptyParagraph = EndingSelection().IsCaret()
                                     && IsStartOfParagraph(EndingSelection().VisibleStart())
                                     && IsEndOfParagraph(EndingSelection().VisibleStart());
    if (styleInEmptyParagraph && selectionIsEmptyParagraph)
    {
      ApplyStyle(styleInEmptyParagraph.get());
    }

    if (preserveSelection && startIndex && endIndex)
    {
      // Fragment creation (using createMarkup) incorrectly uses regular
      // spaces instead of nbsps for some spaces that were rendered (11475), which
      // causes spaces to be collapsed during the move operation.  This results
      // in a call to rangeFromLocationAndLength with a location past the end
      // of the document (which will return null).
      auto scope = dom::CreateRangeSelectingNodeContents(*editableRoot);
      auto startPosition = CreateDeprecatedLegacyPosition(
        ResolveCharacterLocation(scope, destinationIndex + *startIndex, behaviors));
      auto endPosition = CreateDeprecatedLegacyPosition(
        ResolveCharacterLocation(scope, destinationIndex + *endIndex, behaviors));
      SetEndingSelection(
        VisibleSelection(startPosition, endPosition, Affinity::Downstream, originalDirectionality));
    }
  }

  VisibleSelection CompositeEditCommand::ShouldBreakOutOfEmptyListItem() const noexcept
  {
    RefPtr<web::Node> emptyListItem = EnclosingEmptyListItem(EndingSelection().VisibleStart());
    if (!emptyListItem)
    {
      return {};
    }

    RefPtr<ContainerNode> listNode = ShareRefPtr(emptyListItem->ParentNode());
    // FIXME: Can't we do something better when the immediate parent wasn't a list node?
    if (!listNode
        || (!IsHTMLElementOfType(listNode.get(), TagName::ul)
            && !IsHTMLElementOfType(listNode.get(), TagName::ol))
        || !listNode->HasEditableStyle() || listNode == emptyListItem->RootEditableElement())
    {
      return {};
    }

    return VisibleSelection(EndingSelection().Start().Previous(PositionMoveType::BackwardDeletion),
                            EndingSelection().End());
  }

  // FIXME: Send an appropriate shouldDeleteRange call.
  bool CompositeEditCommand::BreakOutOfEmptyListItem() noexcept
  {
    if (ShouldBreakOutOfEmptyListItem().IsNone())
    {
      return false;
    }

    RefPtr<web::Node> emptyListItem = EnclosingEmptyListItem(EndingSelection().VisibleStart());
    RefPtr<ContainerNode> listNode = ShareRefPtr(emptyListItem->ParentNode());
    auto style = EditingStyle::Create(EndingSelection().Start());
    Ref<Document> document = ShareRef(GetDocument());
    style->MergeTypingStyle(*document);

    RefPtr<Element> newBlock;
    if (RefPtr<ContainerNode> blockEnclosingList = ShareRefPtr(listNode->ParentNode()))
    {
      if (IsHTMLElementOfType(blockEnclosingList.get(), TagName::li))
      {
        // listNode is inside another list item
        auto &liElement = Downcast<Element>(*blockEnclosingList);
        if (VisiblePositionAfterNode(*blockEnclosingList) == VisiblePositionAfterNode(*listNode))
        {
          // If listNode appears at the end of the outer list item, then move listNode outside of this list
          // item e.g. <ul><li>hello <ul><li><br></li></ul> </li></ul> should become <ul><li>hello</li>
          // <ul><li><br></li></ul> </ul> after this section If listNode does NOT appear at the end, then we
          // should consider it as a regular paragraph. e.g. <ul><li> <ul><li><br></li></ul> hello</li></ul>
          // should become <ul><li> <div><br></div> hello</li></ul> at the end
          SplitElement(liElement, *listNode);
          RemoveNodePreservingChildren(*listNode->ParentNode());
          newBlock = CreateHTMLElement(*document, u8"li");
        }
        // If listNode does NOT appear at the end of the outer list item, then behave as if in a regular
        // paragraph.
      }
      else if (IsHTMLElementOfType(blockEnclosingList.get(), TagName::ol)
               || IsHTMLElementOfType(blockEnclosingList.get(), TagName::ul))
      {
        newBlock = CreateHTMLElement(*document, u8"li");
      }
    }
    if (!newBlock)
    {
      newBlock = CreateDefaultParagraphElement(*document);
    }

    RefPtr<web::Node> previousListNode =
      Is<Element>(*emptyListItem)
        ? ShareRefPtr<web::Node>(TreeTraversal::PreviousElementSibling(*emptyListItem))
        : ShareRefPtr(emptyListItem->PreviousSibling());
    RefPtr<web::Node> nextListNode =
      Is<Element>(*emptyListItem) ? ShareRefPtr<web::Node>(TreeTraversal::NextElementSibling(*emptyListItem))
                                  : ShareRefPtr(emptyListItem->NextSibling());
    if ((nextListNode && IsListItem(*nextListNode)) || IsListHTMLElement(nextListNode.get()))
    {
      // If emptyListItem follows another list item or nested list, split the list node.
      if (previousListNode && (IsListItem(*previousListNode) || IsListHTMLElement(previousListNode.get())))
      {
        SplitElement(Downcast<Element>(*listNode), *emptyListItem);
      }

      // If emptyListItem is followed by other list item or nested list, then insert newBlock before the list
      // node. Because we have splitted the element, emptyListItem is the first element in the list node. i.e.
      // insert newBlock before ul or ol whose first element is emptyListItem
      (void)InsertNodeBefore(*newBlock, *listNode);
      RemoveNode(*emptyListItem);
    }
    else
    {
      // When emptyListItem does not follow any list item or nested list, insert newBlock after the enclosing
      // list node. Remove the enclosing node if emptyListItem is the only child; otherwise just remove
      // emptyListItem.
      InsertNodeAfter(*newBlock, *listNode);
      RemoveNode(
        (previousListNode && (IsListItem(*previousListNode) || IsListHTMLElement(previousListNode.get())))
          ? *emptyListItem
          : static_cast<web::Node &>(*listNode));
    }

    (void)AppendBlockPlaceholder(*newBlock);
    SetEndingSelection(VisibleSelection(FirstPositionInNode(newBlock.get()), Affinity::Downstream,
                                        EndingSelection().GetDirectionality()));

    style->PrepareToApplyAt(EndingSelection().Start());
    if (!style->IsEmpty())
    {
      ApplyStyle(style.get());
    }

    return true;
  }

  // Operations use this function to avoid inserting content into an anchor when at the start or the end of
  // that anchor, as in NSTextView.
  // FIXME: This is only an approximation of NSTextViews insertion behavior, which varies depending on how
  // the caret was made.
  Position CompositeEditCommand::PositionAvoidingSpecialElementBoundary(const Position &original) noexcept
  {
    if (original.IsNull())
    {
      return original;
    }

    VisiblePosition visiblePos(original);
    RefPtr<Element> enclosingAnchor = EnclosingAnchorElement(original);
    Position result = original;

    if (!enclosingAnchor)
    {
      return result;
    }

    // Don't avoid block level anchors, because that would insert content into the wrong paragraph.
    if (enclosingAnchor && !IsBlock(*enclosingAnchor))
    {
      VisiblePosition firstInAnchor(FirstPositionInNode(enclosingAnchor.get()));
      VisiblePosition lastInAnchor(LastPositionInNode(enclosingAnchor.get()));
      // If visually just after the anchor, insert *inside* the anchor unless it's the last
      // VisiblePosition in the document, to match NSTextView.
      if (visiblePos == lastInAnchor)
      {
        // Make sure anchors are pushed down before avoiding them so that we don't
        // also avoid structural elements like lists and blocks (5142012).
        if (original.DeprecatedNode() != enclosingAnchor
            && original.DeprecatedNode()->ParentNode() != enclosingAnchor)
        {
          PushAnchorElementDown(*enclosingAnchor);
          enclosingAnchor = EnclosingAnchorElement(original);
          if (!enclosingAnchor)
          {
            return original;
          }
        }
        // Don't insert outside an anchor if doing so would skip over a line break.  It would
        // probably be safe to move the line break so that we could still avoid the anchor here.
        Position downstream(visiblePos.DeepEquivalent().Downstream());
        if (LineBreakExistsAtVisiblePosition(visiblePos)
            && dom::TreeQueries::IsDescendant(*downstream.DeprecatedNode(), enclosingAnchor.get()))
        {
          return original;
        }

        result = PositionInParentAfterNode(enclosingAnchor.get());
      }
      // If visually just before an anchor, insert *outside* the anchor unless it's the first
      // VisiblePosition in a paragraph, to match NSTextView.
      if (visiblePos == firstInAnchor)
      {
        // Make sure anchors are pushed down before avoiding them so that we don't
        // also avoid structural elements like lists and blocks (5142012).
        if (original.DeprecatedNode() != enclosingAnchor
            && original.DeprecatedNode()->ParentNode() != enclosingAnchor)
        {
          PushAnchorElementDown(*enclosingAnchor);
          enclosingAnchor = EnclosingAnchorElement(original);
        }
        if (!enclosingAnchor)
        {
          return original;
        }

        result = PositionInParentBeforeNode(enclosingAnchor.get());
      }
    }

    if (result.IsNull() || !EditableRootForPosition(result))
    {
      result = original;
    }

    return result;
  }

  // Splits the tree parent by parent until we reach the specified ancestor. We use VisiblePositions
  // to determine if the split is necessary. Returns the last split node.
  RefPtr<web::Node> CompositeEditCommand::SplitTreeToNode(web::Node &start, web::Node &end,
                                                          bool shouldSplitAncestor) noexcept
  {
    krys_debug_assert(&start != &end);

    RefPtr<web::Node> adjustedEnd = ShareRefPtr(&end);
    if (shouldSplitAncestor && adjustedEnd->ParentNode())
    {
      adjustedEnd = ShareRefPtr(adjustedEnd->ParentNode());
    }

    krys_debug_assert(adjustedEnd);
    RefPtr<web::Node> node;
    for (node = ShareRefPtr(&start); node && adjustedEnd != node->ParentNode();)
    {
      RefPtr<ContainerNode> parentNode = ShareRefPtr(node->ParentNode());
      auto *parentElement = DynamicDowncast<Element>(parentNode.get());
      if (!parentElement || EditingIgnoresContent(*parentNode))
      {
        break;
      }
      // Do not split a node when doing so introduces an empty node.
      VisiblePosition positionInParent = FirstPositionInNode(parentNode.get());
      VisiblePosition positionInNode = FirstPositionInOrBeforeNode(node.get());
      if (positionInParent != positionInNode)
      {
        SplitElement(*parentElement, *node);
      }
      node = parentNode;
    }

    return node;
  }

  Ref<Element> CreateBlockPlaceholderElement(Document &document) noexcept
  {
    return CreateBreakElement(document);
  }
}
