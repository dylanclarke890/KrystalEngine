/*
 * Copyright (C) 2006-2017 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Html/Interaction/Focus/FocusOptions.hpp"

namespace krys::web
{
  class ContainerNode;
  class Document;
  class Element;
  class EventTarget;
  class Node;
}

namespace krys::web::html
{
  /// @brief The focus processing model. A focusable area is an element, or a document standing for its
  /// viewport; a focus chain is a list of such nodes ending with the document.
  /// @see https://html.spec.whatwg.org/multipage/interaction.html#focus
  class FocusAlgorithms
  {
  public:
    using FocusChain = List<Ref<Node>>;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#tabindex-value
    KRYS_NODISCARD static Maybe<int32> TabIndexValue(const Element &element) noexcept;

    /// @brief Whether @p node is inert: an element with an `inert` attribute or a flat tree descendant of
    /// one, or, while its document is blocked by a modal dialog, outside that dialog's flat tree.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#inert
    // FIXME: Fullscreen elements, once there are any.
    KRYS_NODISCARD static bool IsInert(const Node &node) noexcept;

    /// @brief Whether @p element is a focusable area (it is focusable).
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#focusable-area
    KRYS_NODISCARD static bool IsFocusableArea(const Element &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#get-the-focusable-area
    KRYS_NODISCARD static Node *
      GetFocusableArea(Element &focusTarget,
                       html::FocusTrigger focusTrigger = html::FocusTrigger::Other) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#focus-delegate
    KRYS_NODISCARD static Node *
      FocusDelegate(Element &focusTarget,
                    html::FocusTrigger focusTrigger = html::FocusTrigger::Other) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#autofocus-delegate
    KRYS_NODISCARD static Node *AutofocusDelegate(ContainerNode &focusTarget,
                                                  html::FocusTrigger focusTrigger) noexcept;

    /// @brief The focused area of the document if its window has system focus, or null.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#currently-focused-area-of-a-top-level-traversable
    KRYS_NODISCARD static Node *CurrentlyFocusedArea(Document &document) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#focus-chain
    KRYS_NODISCARD static FocusChain GetFocusChain(Node &subject) noexcept;

    /// @brief Run when an element with the `autofocus` attribute is inserted into a document: it becomes one
    /// of the top-level document's autofocus candidates, unless autofocus was processed.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#the-autofocus-attribute
    static void AutofocusInsertionSteps(Element &element) noexcept;

    /// @brief Focuses the first of @p topDocument's autofocus candidates that's focusable, in the rendering
    /// update.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#flush-autofocus-candidates
    static void FlushAutofocusCandidates(Document &topDocument) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#focusing-steps
    static void FocusingSteps(Node &newFocusTarget, Node *fallbackTarget = nullptr,
                              const html::FocusOptions &options = {}) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#unfocusing-steps
    static void UnfocusingSteps(Element &oldFocusTarget) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#focus-update-steps
    static void FocusUpdateSteps(FocusChain oldChain, FocusChain newChain, Node *newFocusTarget,
                                 const html::FocusOptions &options = {}) noexcept;

    /// @brief Fires a focus event named @p e at @p target, and the `focusin`/`focusout` that goes with it.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#fire-a-focus-event
    static void FireFocusEvent(const DOMStringAtom &e, Element &target, EventTarget *relatedTarget) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#has-focus-steps
    KRYS_NODISCARD static bool HasFocusSteps(const Document &target) noexcept;

    /// @brief Focuses what the user activated with a pointer: the nearest click focusable area that is
    /// @p element or one of its flat tree ancestors, or the viewport if there's none.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#click-focusable
    static void FocusForClick(Element &element) noexcept;

    /// @brief The nearest click focusable area that is @p element or one of its flat tree ancestors, if any.
    KRYS_NODISCARD static Element *ClickFocusableInclusiveAncestor(Element &element) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#focus-navigation-scope-owner
    KRYS_NODISCARD static bool IsFocusNavigationScopeOwner(const Node &node) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#associated-focus-navigation-owner
    KRYS_NODISCARD static Node *AssociatedFocusNavigationOwner(const Element &element) noexcept;

    /// @brief Whether @p element is a focusable area with a non-negative tabindex value (an omitted one
    /// counts as 0 for the elements that are focusable by default).
    /// @note Areas in a focus navigation scope whose owner has a negative tabindex value are sequentially
    /// focusable by this test but missing from the sequential focus navigation order.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#sequentially-focusable
    KRYS_NODISCARD static bool IsSequentiallyFocusable(const Element &element) noexcept;

    /// @brief The document's flattened tabindex-ordered focus navigation scope: its sequentially focusable
    /// areas, those with positive tabindex values first (ascending), then the rest in shadow-including tree
    /// order, each scope (shadow trees, slots) navigated as a whole.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#sequential-focus-navigation-order
    KRYS_NODISCARD static List<Element *> SequentialFocusNavigationOrder(Document &document) noexcept;

    /// @brief Moves the focus to the next (@p direction `Forward`) or previous (`Backward`) suitable
    /// sequentially focusable area, from the focused area or the sequential focus navigation starting point
    /// inside it, wrapping around at the end of the document. The new focused element is focus visible.
    /// @return Whether there was an area to move to.
    /// @see https://html.spec.whatwg.org/#sequential-navigation
    // FIXME: Navigables (frames), and moving the focus out to the host, once it can take it.
    static bool SequentialNavigation(Document &document, html::FocusDirection direction) noexcept;

    /// @brief Moves the focus to the nearest keyboard focusable element in @p direction (`Up`, `Down`, `Left`
    /// or `Right`) from the focused element (or the edge of the viewport), searching the scrollable box
    /// around it and then the boxes around that, and scrolling a box a line when it has nothing to move to.
    /// The new focused element is focus visible.
    /// @return Whether the focus moved or a box scrolled.
    // FIXME: Frames.
    static bool DirectionalNavigation(Document &document, html::FocusDirection direction) noexcept;

    /// @brief Updates @p document when its window gains or loses system focus: its focused and active flag,
    /// and a `focus` or `blur` event at its focused element, which stays focused.
    static void SystemFocusChanged(Document &document, bool focused) noexcept;

  private:
    /// @brief Designates @p element (or the viewport, if it's null) as the focused area of @p document,
    /// updating the elements' focus state.
    static void DesignateFocusedArea(Document &document, Element *element,
                                     html::FocusVisibility visibility) noexcept;
  };
}
