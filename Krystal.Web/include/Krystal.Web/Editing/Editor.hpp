/*
 * Copyright (C) 2006-2020 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/TriState.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Web/Editing/CompositionUnderline.hpp"
#include "Krystal.Web/Editing/EditAction.hpp"
#include "Krystal.Web/Editing/EditingBehavior.hpp"
#include "Krystal.Web/Editing/Selection/TemporarySelectionChange.hpp"
#include "Krystal.Web/Editing/TextIteratorBehavior.hpp"

namespace krys::net
{
  class Url;
}

namespace krys::web::dom
{
  class Range;
  struct SimpleRange;
  class StaticRange;
}

namespace krys::web::ui_events
{
  enum class TextEventInputType : uint8;
}

namespace krys::web::css
{
  class StyleProperties;
}

namespace krys::web
{
  class CompositeEditCommand;
  class DataTransfer;
  class Document;
  class DocumentFragment;
  class EditCommandComposition;
  class EditingStyle;
  class EditorClient;
  class EditorInternalCommand;
  class Element;
  class Event;
  class Frame;
  class KeyboardEvent;
  class Pasteboard;
  class ProhibitScrollingWhenChangingContentSizeForScope;
  class Text;
  class TextEvent;
  class VisibleSelection;

  struct ScrollAlignment;

  enum class FrameSelectionSetSelectionOption : uint8;
  enum class RevealExtentOption : bool;
  enum class SelectionDirection : uint8;
  enum class TextGranularity : uint8;
  enum class WritingDirection : uint8;

  enum class EditorCommandSource : uint8
  {
    MenuOrKeyBinding,
    DOM,
    DOMWithUserInterface,
  };

  enum class EditorParagraphSeparator : bool
  {
    div,
    p,
  };

  enum class EditorPasteOption : uint8
  {
    AllowPlainText,
  };

  consteval EditorPasteOption MaxEnumValue(EditorPasteOption) noexcept
  {
    return EditorPasteOption::AllowPlainText;
  }

  /// @brief Keeps a frame's selection changes from reaching the editor's clients while it lives.
  class IgnoreSelectionChangeForScope
  {
    KRYS_NON_COPY_MOVABLE(IgnoreSelectionChangeForScope);

  private:
    TemporarySelectionChange _selectionChange;

  public:
    explicit IgnoreSelectionChangeForScope(web::Frame &frame) noexcept;

    ~IgnoreSelectionChangeForScope() noexcept = default;

    void Invalidate() noexcept
    {
      _selectionChange.Invalidate();
    }
  };

  enum class EditorActionSpecifier : bool
  {
    CutAction,
    CopyAction,
  };

  /// @brief A document's editor: the commands that act on its selection (moving and extending it, selecting
  /// and copying), the keys bound to them, the clipboard, and the text an input method composes.
  // FIXME: Editing commands (typing, deleting, cutting, pasting, styling, undo and redo), the typing style,
  // and the editor's responses to selection and content changes, with editing commands, form controls and
  // text input. (There's no spelling and grammar, text checking, mark and kill ring or find; see
  // DIFFERENCES.md.)
  class Editor
  {
    KRYS_NON_COPY_MOVABLE(Editor);

  private:
    Document &_document;
    RefPtr<CompositeEditCommand> _lastEditCommand;
    // While typing, the page doesn't scroll as the text changes its size, until the typing command is
    // applied.
    UniquePtr<ProhibitScrollingWhenChangingContentSizeForScope>
      _prohibitScrollingDueToContentSizeChangesWhileTyping;
    EditorParagraphSeparator _defaultParagraphSeparator {EditorParagraphSeparator::div};
    bool _copyingFromMenuOrKeyBinding {false};
    bool _pastingFromMenuOrKeyBinding {false};
    bool _overwriteModeEnabled {false};
    bool _ignoreSelectionChanges {false};

    // A live range, so the page's edits move it; once they take its text away, the composition is lost.
    RefPtr<dom::Range> _compositionRange;
    // Offsets in the composition's text.
    List<CompositionUnderline> _customCompositionUnderlines;

  public:
    enum class FromMenuOrKeyBinding : bool
    {
      No,
      Yes,
    };

    enum class RevealSelection : bool
    {
      No,
      Yes,
    };

    /// @brief An editor command by name, bound to the document and the source it came from.
    class Command
    {
    private:
      const EditorInternalCommand *_command {nullptr};
      EditorCommandSource _source {EditorCommandSource::MenuOrKeyBinding};
      RefPtr<Document> _document;

    public:
      Command() noexcept = default;

      Command(const EditorInternalCommand *command, EditorCommandSource source, Document &document) noexcept;

      bool Execute(utf8_stringview parameter = {}, Event *triggeringEvent = nullptr) const noexcept;

      bool Execute(Event *triggeringEvent) const noexcept;

      KRYS_NODISCARD bool IsSupported() const noexcept;

      KRYS_NODISCARD bool IsEnabled(Event *triggeringEvent = nullptr) const noexcept;

      KRYS_NODISCARD bool IsTextInsertion() const noexcept;

      KRYS_NODISCARD bool AllowExecutionWhenDisabled() const noexcept;

      /// @brief Whether the command's effect is on the current selection (bold text for `Bold`); false for
      /// an unsupported command or one without a state.
      KRYS_NODISCARD TriState State(Event *triggeringEvent = nullptr) const noexcept;

      /// @brief The command's value for the current selection (the font for `FontName`); "true" or "false"
      /// for a command with a state but no value, and empty for an unsupported command or one with neither.
      KRYS_NODISCARD utf8_string Value(Event *triggeringEvent = nullptr) const noexcept;

    private:
      KRYS_NODISCARD web::Frame *Frame() const noexcept;
    };

    explicit Editor(Document &document) noexcept;

    ~Editor() noexcept;

    KRYS_NODISCARD Document &GetDocument() const noexcept
    {
      return _document;
    }

    /// @brief The host's side of the editor; null when the document has no page.
    KRYS_NODISCARD EditorClient *Client() const noexcept;

    /// @brief Lets the editor client run the command @p event is bound to.
    /// @return Whether it did, so the event's default action is done.
    bool HandleKeyboardEvent(KeyboardEvent &event) noexcept;

    /// @brief Lets the editor client mark a `keydown` an input method handled, before it's dispatched.
    void HandleInputMethodKeydown(KeyboardEvent &event) noexcept;

    /// @brief Lets the editor client apply what an input method made of a key, after its `keydown`.
    void DidDispatchInputMethodKeydown(KeyboardEvent &event) noexcept;

    using PasteOption = EditorPasteOption;

    bool TryDHTMLCopy() noexcept;

    bool TryDHTMLCut() noexcept;

    /// @brief Whether the selection is in an editable context, where it can be cut.
    /// @see https://w3c.github.io/clipboard-apis/#editable-context
    KRYS_NODISCARD bool CanCut() const noexcept;

    KRYS_NODISCARD bool CanCopy() const noexcept;

    KRYS_NODISCARD bool CanPaste() const noexcept;

    /// @brief Fires `cut`, then cuts the selection to the system clipboard unless the event was cancelled.
    /// @return False if nothing could be cut.
    /// @see https://w3c.github.io/clipboard-apis/#cut-action
    bool Cut(FromMenuOrKeyBinding fromMenuOrKeyBinding = FromMenuOrKeyBinding::No) noexcept;

    /// @brief Fires `copy`, then copies the selection to the system clipboard unless the event was
    /// cancelled.
    /// @see https://w3c.github.io/clipboard-apis/#copy-action
    bool Copy(FromMenuOrKeyBinding fromMenuOrKeyBinding = FromMenuOrKeyBinding::No) noexcept;

    /// @brief Fires `paste`, then pastes the system clipboard at the selection unless the event was
    /// cancelled.
    /// @return False if the event was cancelled, or there's nowhere to paste.
    /// @see https://w3c.github.io/clipboard-apis/#paste-action
    bool Paste(FromMenuOrKeyBinding fromMenuOrKeyBinding = FromMenuOrKeyBinding::No) noexcept;

    bool Paste(Pasteboard &pasteboard,
               FromMenuOrKeyBinding fromMenuOrKeyBinding = FromMenuOrKeyBinding::No) noexcept;

    void PasteAsPlainText(FromMenuOrKeyBinding fromMenuOrKeyBinding = FromMenuOrKeyBinding::No) noexcept;

    /// @brief Fires `textInput` for pasting @p pastingText at the selection's target; its default action
    /// replaces the selection.
    void PasteAsPlainText(utf8_stringview pastingText, bool smartReplace) noexcept;

    void PasteAsFragment(Ref<DocumentFragment> &&pastingFragment, bool smartReplace, bool matchStyle,
                         EditAction action = EditAction::Paste) noexcept;

    KRYS_NODISCARD bool IsPastingFromMenuOrKeyBinding() const noexcept
    {
      return _pastingFromMenuOrKeyBinding;
    }

    KRYS_NODISCARD bool IsCopyingFromMenuOrKeyBinding() const noexcept
    {
      return _copyingFromMenuOrKeyBinding;
    }

    KRYS_NODISCARD static utf8_string ReadPlainTextFromPasteboard(Pasteboard &pasteboard) noexcept;

    /// @brief Writes the selection's text and markup (with its styles inlined) to @p pasteboard.
    void WriteSelectionToPasteboard(Pasteboard &pasteboard) noexcept;

    /// @brief Writes @p url, titled @p title, to @p pasteboard.
    static void CopyUrl(const net::Url &url, utf8_stringview title, Pasteboard &pasteboard) noexcept;

    /// @brief Writes the image @p imageElement shows to @p pasteboard: its URL, titled @p title, and its
    /// markup.
    // FIXME: The image itself, with images on the pasteboard.
    static void WriteImageToPasteboard(Pasteboard &pasteboard, Element &imageElement, const net::Url &url,
                                       utf8_stringview title) noexcept;

    /// @brief The pasteboard's richest content as a fragment to paste at @p context.
    /// @param allowPlainText Whether plain text may be read when there's no richer content.
    /// @param chosePlainText Set to whether the fragment was made from plain text.
    KRYS_NODISCARD RefPtr<DocumentFragment> WebContentFromPasteboard(Pasteboard &pasteboard,
                                                                     const dom::SimpleRange &context,
                                                                     bool allowPlainText,
                                                                     bool &chosePlainText) noexcept;

    /// @brief The command named @p commandName (ignoring ASCII case), from a menu or key binding.
    KRYS_NODISCARD Command GetCommand(utf8_stringview commandName) noexcept;

    KRYS_NODISCARD Command GetCommand(utf8_stringview commandName, EditorCommandSource source) noexcept;

    /// @brief Works without a frame.
    KRYS_NODISCARD static bool CommandIsSupportedFromMenuOrKeyBinding(utf8_stringview commandName) noexcept;

    KRYS_NODISCARD EditingBehavior Behavior() const noexcept;

    void TextFieldDidBeginEditing(Element &element) noexcept;

    void TextFieldDidEndEditing(Element &element) noexcept;

    void TextDidChangeInTextField(Element &element) noexcept;

    bool DoTextFieldCommandFromEvent(Element &element, KeyboardEvent *event) noexcept;

    void TextWillBeDeletedInTextField(Element &input) noexcept;

    void TextDidChangeInTextArea(Element &element) noexcept;

    /// @brief The element a new paragraph is made of: a `div`, or a `p`.
    KRYS_NODISCARD EditorParagraphSeparator DefaultParagraphSeparator() const noexcept
    {
      return _defaultParagraphSeparator;
    }

    void SetDefaultParagraphSeparator(EditorParagraphSeparator separator) noexcept
    {
      _defaultParagraphSeparator = separator;
    }

    /// @brief The selection a command triggered by @p event works on: a text control's own selection when
    /// the event is at one the frame's selection isn't in.
    KRYS_NODISCARD VisibleSelection SelectionForCommand(Event *event) const noexcept;

    KRYS_NODISCARD utf8_string SelectedText() const noexcept;

    KRYS_NODISCARD utf8_string SelectedTextForDataTransfer() const noexcept;

    KRYS_NODISCARD bool CanEdit() const noexcept;

    KRYS_NODISCARD bool CanEditRichly() const noexcept;

    KRYS_NODISCARD bool CanDelete() const noexcept;

    KRYS_NODISCARD static bool CanDeleteRange(const dom::SimpleRange &range) noexcept;

    KRYS_NODISCARD bool ShouldDeleteRange(const Maybe<dom::SimpleRange> &range) const noexcept;

    KRYS_NODISCARD bool SmartInsertDeleteEnabled() const noexcept;

    KRYS_NODISCARD bool CanSmartCopyOrDelete() noexcept;

    KRYS_NODISCARD Maybe<dom::SimpleRange> SelectedRange() noexcept;

    /// @brief Applies @p style to the selected content, or, at a caret, to what's typed next (its block
    /// properties apply to the paragraph straight away). `beforeinput` and `input` are fired at the editing
    /// host around it.
    void ApplyStyle(const css::StyleProperties *style, EditAction editingAction) noexcept;

    void ApplyStyle(const RefPtr<EditingStyle> &style, EditAction editingAction) noexcept;

    /// @brief Applies @p style to the paragraphs the selection touches.
    void ApplyParagraphStyle(const css::StyleProperties *style, EditAction editingAction) noexcept;

    /// @brief `ApplyStyle`, when @p style has properties and the selection is richly editable.
    void ApplyStyleToSelection(const css::StyleProperties *style, EditAction editingAction) noexcept;

    /// @brief `ApplyParagraphStyle`, when @p style has properties and the selection is richly editable.
    void ApplyParagraphStyleToSelection(const css::StyleProperties *style, EditAction editingAction) noexcept;

    /// @brief Merges @p style into the typing style, applying its block properties to the paragraph.
    void ComputeAndSetTypingStyle(EditingStyle &style, EditAction editingAction) noexcept;

    /// @brief Sets the base direction of the focused text field (its `dir` attribute), or of the paragraphs
    /// the selection touches (their `direction`). A text field ignores `WritingDirection::Natural`.
    void SetBaseWritingDirection(WritingDirection direction) noexcept;

    /// @brief Inserts typed text, firing `textInput` at the event's target first.
    bool InsertText(utf8_stringview text, Event *triggeringEvent,
                    ui_events::TextEventInputType inputType) noexcept;

    bool InsertText(utf8_stringview text, Event *triggeringEvent) noexcept;

    bool InsertTextWithoutSendingTextEvent(utf8_stringview text, bool selectInsertedText,
                                           TextEvent *triggeringEvent) noexcept;

    bool InsertLineBreak() noexcept;

    bool InsertParagraphSeparator() noexcept;

    /// @brief The default action of a `textInput` event: inserts its text, or pastes its fragment.
    /// @return Whether it was handled.
    bool HandleTextEvent(TextEvent &event) noexcept;

    bool DeleteWithDirection(SelectionDirection direction, TextGranularity granularity,
                             bool shouldAddToKillRing, bool isTypingAction) noexcept;

    void DeleteSelectionWithSmartDelete(bool smartDelete,
                                        EditAction editingAction = EditAction::Delete) noexcept;

    void PerformDelete() noexcept;

    void ReplaceSelectionWithFragment(DocumentFragment &fragment, bool selectReplacement, bool smartReplace,
                                      bool matchStyle,
                                      EditAction editingAction = EditAction::Insert) noexcept;

    void ReplaceSelectionWithText(utf8_stringview text, bool selectReplacement, bool smartReplace,
                                  EditAction editingAction = EditAction::Insert) noexcept;

    void RevealSelectionAfterEditingOperation(const ScrollAlignment &alignment,
                                              RevealExtentOption revealExtentOption) noexcept;

    void RevealSelectionAfterEditingOperation() noexcept;

    /// @brief Fires `beforeinput` for a command about to be applied.
    /// @return Whether to go on and apply it.
    bool WillApplyEditing(CompositeEditCommand &command,
                          const List<RefPtr<dom::StaticRange>> &targetRanges) noexcept;

    /// @brief Selects the command's result, fires `input`, and registers the command to be undone.
    void AppliedEditing(CompositeEditCommand &command) noexcept;

    bool WillUnapplyEditing(const EditCommandComposition &composition) const noexcept;

    void UnappliedEditing(EditCommandComposition &composition) noexcept;

    static bool WillReapplyEditing(const EditCommandComposition &composition) noexcept;

    void ReappliedEditing(EditCommandComposition &composition) noexcept;

    KRYS_NODISCARD bool CanUndo() const noexcept;

    void Undo() noexcept;

    KRYS_NODISCARD bool CanRedo() const noexcept;

    void Redo() noexcept;

    KRYS_NODISCARD CompositeEditCommand *LastEditCommand() const noexcept;

    /// @brief Whether typing replaces the characters after the caret rather than inserting before them.
    KRYS_NODISCARD bool IsOverwriteModeEnabled() const noexcept
    {
      return _overwriteModeEnabled;
    }

    // FIXME: Showing a block cursor while overwriting (setShouldShowBlockCursor), with carets.
    void ToggleOverwriteModeEnabled() noexcept
    {
      _overwriteModeEnabled = !_overwriteModeEnabled;
    }

    void RespondToChangedContents(const VisibleSelection &endingSelection) noexcept;

    /// @brief Tells the editor client the selection changed.
    void RespondToChangedSelection(const VisibleSelection &oldSelection,
                                   EnumSet<FrameSelectionSetSelectionOption> options) noexcept;

    /// @brief Inserts the text an input method confirmed, firing `textInput` first.
    bool InsertTextForConfirmedComposition(utf8_stringview text) noexcept;

    // International text input composition.
    /// @brief Whether there's a composition whose text is still in the document.
    KRYS_NODISCARD bool HasComposition() const noexcept;

    /// @brief Whether the page's edits took the composition's text away, without the composition ending.
    KRYS_NODISCARD bool HasLostComposition() const noexcept;

    /// @brief Sets the text an input method composes, replacing the composition (or else the selection) with
    /// @p text, underlined by @p underlines, with @p selectionStart to @p selectionEnd selected (offsets in
    /// @p text's code units); empty @p text cancels the composition. Fires `compositionstart` (with the text
    /// it replaces) when one starts, `compositionupdate` while it has text, and `compositionend` when it's
    /// cancelled.
    void SetComposition(utf8_stringview text, const List<CompositionUnderline> &underlines,
                        uint32 selectionStart, uint32 selectionEnd) noexcept;

    /// @brief Confirms the composition as it is: its text stays, and `compositionend` fires.
    void ConfirmComposition() noexcept;

    /// @brief Confirms the composition as @p text, or inserts @p text in place of the selection if there's
    /// none.
    void ConfirmComposition(utf8_stringview text) noexcept;

    /// @brief Confirms the composition, or cancels it if the selection has left it, and tells the client.
    void ConfirmOrCancelCompositionAndNotifyClient() noexcept;

    /// @brief Drops the composition, leaving its text as it is, and `compositionend` fires with no data (to
    /// remove the text, set an empty composition).
    void CancelComposition() noexcept;

    /// @brief Cancels the composition if the selection isn't within it.
    /// @return Whether it did.
    bool CancelCompositionIfSelectionIsInvalid() noexcept;

    /// @brief The composition's text, or null if there's none.
    KRYS_NODISCARD Maybe<dom::SimpleRange> CompositionRange() const noexcept;

    /// @brief The selection within the composition, relative to its start.
    /// @return Whether the selection is within the composition.
    bool GetCompositionSelection(uint32 &selectionStart, uint32 &selectionEnd) const noexcept;

    /// @brief The text node the composition is in, for painting it.
    KRYS_NODISCARD Text *CompositionNode() const noexcept;

    /// @brief The composition's start offset in its text node, or 0 if there's none.
    KRYS_NODISCARD uint32 CompositionStart() const noexcept;

    /// @brief The composition's end offset in its text node, or 0 if there's none.
    KRYS_NODISCARD uint32 CompositionEnd() const noexcept;

    KRYS_NODISCARD bool CompositionUsesCustomUnderlines() const noexcept
    {
      return !_customCompositionUnderlines.empty();
    }

    /// @brief The composition's underlines, with offsets in its text.
    KRYS_NODISCARD const List<CompositionUnderline> &CustomCompositionUnderlines() const noexcept
    {
      return _customCompositionUnderlines;
    }

    /// @brief Ignores selection changes (they don't cancel the composition) until called with false.
    void SetIgnoreSelectionChanges(
      bool ignore, RevealSelection shouldRevealExistingSelection = RevealSelection::Yes) noexcept;

    KRYS_NODISCARD bool IgnoreSelectionChanges() const noexcept
    {
      return _ignoreSelectionChanges;
    }

    /// @brief The first line's rect of @p range in absolute coordinates (the caret's, without its width, when
    /// it's collapsed), for placing an input method's windows.
    KRYS_NODISCARD static RectI FirstRectForRange(const dom::SimpleRange &range) noexcept;

    void CloseTyping() noexcept;

    KRYS_NODISCARD RefPtr<Element> FindEventTargetFrom(const VisibleSelection &selection) const noexcept;

    KRYS_NODISCARD bool ShouldInsertFragment(DocumentFragment &fragment,
                                             const Maybe<dom::SimpleRange> &replacingDOMRange) const noexcept;

    KRYS_NODISCARD bool ShouldInsertText(utf8_stringview text,
                                         const Maybe<dom::SimpleRange> &range) const noexcept;

  private:
    enum class SetCompositionMode : bool
    {
      ConfirmComposition,
      CancelComposition,
    };

    void SelectComposition() noexcept;

    void SetComposition(utf8_stringview text, SetCompositionMode mode) noexcept;

    /// @brief Ends the composition, keeping its text, and tells the client the input method's is discarded.
    void CancelCompositionAndNotifyClient() noexcept;

    KRYS_NODISCARD utf8_string SelectedText(TextIteratorBehaviors behaviors) const noexcept;

    KRYS_NODISCARD RefPtr<Element> FindEventTargetFromSelection() const noexcept;

    void PerformCutOrCopy(EditorActionSpecifier action) noexcept;

    void PasteAsPlainTextWithPasteboard(Pasteboard &pasteboard) noexcept;

    void PasteWithPasteboard(Pasteboard *pasteboard, EnumSet<PasteOption> options) noexcept;

    KRYS_NODISCARD bool CanSmartReplaceWithPasteboard(Pasteboard &pasteboard) noexcept;

    void ChangeSelectionAfterCommand(const VisibleSelection &newSelection,
                                     EnumSet<FrameSelectionSetSelectionOption> options) noexcept;

    KRYS_NODISCARD bool ShouldSmartDelete() noexcept;
  };
}
