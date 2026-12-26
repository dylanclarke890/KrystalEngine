/*
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Editing/Commands/InsertLineBreakCommand.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/NodeAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/EditingStyle.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisibleUnits.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Rendering/RenderObject.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"

namespace krys::web
{
  InsertLineBreakCommand::InsertLineBreakCommand(Document &document) noexcept : CompositeEditCommand(document)
  {
  }

  Ref<InsertLineBreakCommand> InsertLineBreakCommand::Create(Document &document) noexcept
  {
    return CreateRef<InsertLineBreakCommand>(document);
  }

  bool InsertLineBreakCommand::PreservesTypingStyle() const noexcept
  {
    return true;
  }

  // Whether we should insert a break element or a '\n'.
  bool InsertLineBreakCommand::ShouldUseBreakElement(const Position &position) noexcept
  {
    // An editing position like [input, 0] actually refers to the position before
    // the input element, and in that case we need to check the input element's
    // parent's renderer.
    auto *node = position.ParentAnchoredEquivalent().DeprecatedNode();
    return node && RenderedStyleOf(*node)
           && !css::computed::PreservesNewlines(RenderedStyleOf(*node)->WhiteSpaceCollapse());
  }

  void InsertLineBreakCommand::DoApply() noexcept
  {
    DeleteSelection();
    VisibleSelection selection = EndingSelection();
    if (selection.IsNoneOrOrphaned())
    {
      return;
    }

    VisiblePosition caret(selection.VisibleStart());
    // FIXME: If the node is hidden, we should still be able to insert text.
    // For now, we return to avoid a crash.  https://bugs.webkit.org/show_bug.cgi?id=40342
    if (caret.IsNull())
    {
      return;
    }

    Position position(caret.DeepEquivalent());

    position = PositionAvoidingSpecialElementBoundary(position);
    position = PositionOutsideTabSpan(position);

    if (!IsEditablePosition(position))
    {
      return;
    }

    Ref<Document> document = ShareRef(GetDocument());
    RefPtr<web::Node> nodeToInsert;
    if (ShouldUseBreakElement(position))
    {
      nodeToInsert = CreateHTMLElement(*document, u8"br");
    }
    else
    {
      nodeToInsert = document->CreateTextNode(u8"\n");
    }

    auto cloneWithoutChildren = [&](web::Node &node) -> Ref<web::Node>
    {
      auto clone = dom::NodeAlgorithms::CloneNode(node, &*document, false);
      krys_debug_assert(!clone.HasException());
      return clone.ReleaseValue();
    };

    // FIXME: Need to merge text nodes when inserting just after or before text.
    (void)document->UpdateLayoutIgnorePendingStylesheets();
    if (IsEndOfParagraph(caret) && !LineBreakExistsAtVisiblePosition(caret))
    {
      bool needExtraLineBreak = !IsHTMLElementOfType(position.DeprecatedNode(), TagName::hr)
                                && !IsHTMLElementOfType(position.DeprecatedNode(), TagName::table);

      InsertNodeAt(*nodeToInsert, position);

      if (needExtraLineBreak)
      {
        (void)InsertNodeBefore(*cloneWithoutChildren(*nodeToInsert), *nodeToInsert);
      }

      VisiblePosition endingPosition(PositionBeforeNode(nodeToInsert.get()));
      SetEndingSelection(VisibleSelection(endingPosition, EndingSelection().GetDirectionality()));
    }
    else if (position.DeprecatedEditingOffset() <= CaretMinOffset(*position.DeprecatedNode()))
    {
      InsertNodeAt(*nodeToInsert, position);

      // Insert an extra br or '\n' if the just inserted one collapsed.
      if (!IsStartOfParagraph(PositionBeforeNode(nodeToInsert.get())))
      {
        (void)InsertNodeBefore(*cloneWithoutChildren(*nodeToInsert), *nodeToInsert);
      }

      SetEndingSelection(VisibleSelection(PositionInParentAfterNode(nodeToInsert.get()), Affinity::Downstream,
                                          EndingSelection().GetDirectionality()));
      // If we're inserting after all of the rendered text in a text node, or into a non-text node,
      // a simple insertion is sufficient.
    }
    else if (position.DeprecatedEditingOffset() >= CaretMaxOffset(*position.DeprecatedNode())
             || !Is<Text>(*position.DeprecatedNode()))
    {
      InsertNodeAt(*nodeToInsert, position);
      SetEndingSelection(VisibleSelection(PositionInParentAfterNode(nodeToInsert.get()), Affinity::Downstream,
                                          EndingSelection().GetDirectionality()));
    }
    else if (RefPtr<Text> textNode = ShareRefPtr(DynamicDowncast<Text>(*position.DeprecatedNode())))
    {
      // Split a text node
      SplitTextNode(*textNode, static_cast<uint32>(position.DeprecatedEditingOffset()));
      (void)InsertNodeBefore(*nodeToInsert, *textNode);
      Position endingPosition = FirstPositionInNode(textNode.get());

      // Handle whitespace that occurs after the split
      (void)document->UpdateLayoutIgnorePendingStylesheets();
      if (!endingPosition.IsRenderedCharacter())
      {
        Position positionBeforeTextNode(PositionInParentBeforeNode(textNode.get()));
        // Clear out all whitespace and insert one non-breaking space
        DeleteInsignificantTextDownstream(endingPosition);
        krys_debug_assert(
          !RenderedStyleOf(*textNode)
          || css::computed::CollapsesWhiteSpace(RenderedStyleOf(*textNode)->WhiteSpaceCollapse()));
        // Deleting insignificant whitespace will remove textNode if it contains nothing but insignificant
        // whitespace.
        if (textNode->IsConnected())
        {
          InsertTextIntoNode(*textNode, 0, NonBreakingSpaceString());
        }
        else
        {
          auto nbspNode = document->CreateTextNode(utf8_string(NonBreakingSpaceString()));
          InsertNodeAt(*nbspNode, positionBeforeTextNode);
          endingPosition = FirstPositionInNode(nbspNode.get());
        }
      }

      SetEndingSelection(
        VisibleSelection(endingPosition, Affinity::Downstream, EndingSelection().GetDirectionality()));
    }

    // Handle the case where there is a typing style.

    RefPtr<EditingStyle> typingStyle = ShareRefPtr(document->Selection().TypingStyle());

    if (typingStyle && !typingStyle->IsEmpty())
    {
      // Apply the typing style to the inserted line break, so that if the selection
      // leaves and then comes back, new input will have the right style.
      // FIXME: We shouldn't always apply the typing style to the line break here,
      // see <rdar://problem/5794462>.
      ApplyStyle(typingStyle.get(), FirstPositionInOrBeforeNode(nodeToInsert.get()),
                 LastPositionInOrAfterNode(nodeToInsert.get()));
      // Even though this applyStyle operates on a Range, it still sets an endingSelection().
      // It tries to set a VisibleSelection around the content it operated on. So, that VisibleSelection
      // will either (a) select the line break we inserted, or it will (b) be a caret just
      // before the line break (if the line break is at the end of a block it isn't selectable).
      // So, this next call sets the endingSelection() to a caret just after the line break
      // that we inserted, or just before it if it's at the end of a block.
      SetEndingSelection(VisibleSelection(EndingSelection().VisibleEnd()));
    }

    RebalanceWhitespace();
  }
}
