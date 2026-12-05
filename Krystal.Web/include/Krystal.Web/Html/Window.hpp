/*
 * Copyright (C) 2006-2017 Apple Inc. All rights reserved.
 * Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies)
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
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Dom/Events/Event.hpp"
#include "Krystal.Web/Dom/Events/EventTarget.hpp"
#include "Krystal.Web/Dom/Types/DOMHighResTimeStamp.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Html/Attributes/EventHandlerAttributes.hpp"
#include "Krystal.Web/Html/EventLoop/AnimationFrameCallbacks.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollOptions.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::dom
{
  class EventDispatcher;
}

namespace krys::web::html
{
  class CloseWatcherManager;
  class CustomElementRegistry;
}

namespace krys::web
{
  class Clipboard;
  class CSSStyleDeclaration;
  class Document;
  class Element;
  class Frame;
  class HTMLCollection;
  class MediaQueryList;
  class Selection;
  class VisualViewport;

  /// @brief A document's window: the global object of the document a frame shows, which the window events
  /// (`load`, `resize` and the others) fire at, and which the document's events bubble to.
  /// @note The document makes its window as it becomes a frame's document, and keeps it.
  /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#the-window-object
  class Window final : public EventTarget
  {
    KRYS_TYPE_CAST_TRAITS_ACCESS();
    KRYS_NON_COPY_MOVABLE(Window);

  private:
    WeakPtr<web::Document> _document;
    RefPtr<html::CustomElementRegistry> _customElementRegistry;
    mutable RefPtr<html::CloseWatcherManager> _closeWatcherManager;
    mutable RefPtr<web::Clipboard> _clipboard;
    mutable RefPtr<VisualViewport> _visualViewport;
    /// @brief The host's time as the window was made, which timestamps count from.
    /// @see https://w3c.github.io/hr-time/#dfn-get-time-origin-timestamp
    MonotonicTime::duration _timeOrigin {};
    /// @brief The timestamp of the rendering update in progress, if any.
    Maybe<DOMHighResTimeStamp> _frozenNowTimestamp;
    /// @brief When the window was last activated by the user, as a timestamp: positive infinity if it never
    /// was, negative infinity once an API consumed the activation.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#last-activation-timestamp
    DOMHighResTimeStamp _lastActivationTimestamp;
    /// @brief Consumed by close watchers, so a page can't block closing without the user's activation.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#has-history-action-activation
    bool _hasHistoryActionActivation {false};
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#has-sticky-activation
    bool _hasStickyActivation {false};

    explicit Window(web::Document &document) noexcept;

  public:
    ~Window() noexcept override;

    /// @brief A window for @p document, which must be in a frame.
    KRYS_NODISCARD static Ref<web::Window> Create(web::Document &document) noexcept;

#pragma region Window - https://html.spec.whatwg.org/multipage/nav-history-apis.html#window

    /// @brief The window's document (its associated `Document`), unless it has been destroyed.
    /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#concept-document-window
    KRYS_NODISCARD web::Document *Document() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/custom-elements.html#dom-window-customelements
    KRYS_NODISCARD html::CustomElementRegistry &CustomElements() noexcept
    {
      return EnsureCustomElementRegistry();
    }

    /// @brief Asks the host to bring the window to the front.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-window-focus
    void Focus() noexcept;

    /// @brief The document's named objects of name @p name (`embed`, `form`, `img` and `object` elements by
    /// their `name`, and HTML elements by their ID): the element if there's one, an `HTMLCollection` of them
    /// if there are several, nothing if there are none.
    /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#dom-window-nameditem
    KRYS_NODISCARD Maybe<Variant<RefPtr<Element>, RefPtr<HTMLCollection>>>
      NamedItem(DOMStringView name) const noexcept;

#pragma endregion

#pragma region Window (CSSOM extensions) - https://drafts.csswg.org/cssom/#extensions-to-the-window-interface

    /// @brief The resolved values of @p element's properties, or of its pseudo-element @p pseudoElement (such
    /// as `::before`).
    /// @see https://drafts.csswg.org/cssom/#dom-window-getcomputedstyle
    KRYS_NODISCARD static Ref<CSSStyleDeclaration>
      GetComputedStyle(Element &element, const CSSOMString &pseudoElement = {}) noexcept;

#pragma endregion

#pragma region Window (CSSOM View extensions) - https://drafts.csswg.org/cssom-view/#extensions-to-the-window-interface

    /// @brief A new `MediaQueryList` for @p query, evaluated against the window's document; null if the
    /// document has been destroyed.
    /// @see https://drafts.csswg.org/cssom-view/#dom-window-matchmedia
    KRYS_NODISCARD RefPtr<MediaQueryList> MatchMedia(DOMStringView query) noexcept;

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-visualviewport
    KRYS_NODISCARD VisualViewport &GetVisualViewport() const noexcept;

    /// @brief The viewport's width, with its scrollbar, in CSS pixels.
    /// @see https://drafts.csswg.org/cssom-view/#dom-window-innerwidth
    KRYS_NODISCARD int32 InnerWidth() const noexcept;

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-innerheight
    KRYS_NODISCARD int32 InnerHeight() const noexcept;

    /// @brief How far the viewport is scrolled across, in CSS pixels.
    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scrollx
    KRYS_NODISCARD int32 ScrollX() const noexcept;

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-pagexoffset
    KRYS_NODISCARD int32 PageXOffset() const noexcept
    {
      return ScrollX();
    }

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scrolly
    KRYS_NODISCARD int32 ScrollY() const noexcept;

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-pageyoffset
    KRYS_NODISCARD int32 PageYOffset() const noexcept
    {
      return ScrollY();
    }

    /// @brief Scrolls the viewport to @p options' position, in CSS pixels; a missing coordinate stays.
    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scroll
    void ScrollTo(const ScrollToOptions &options = {}) const noexcept;

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scroll
    void ScrollTo(double x, double y) const noexcept;

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scroll
    void Scroll(const ScrollToOptions &options = {}) const noexcept
    {
      ScrollTo(options);
    }

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scroll
    void Scroll(double x, double y) const noexcept
    {
      ScrollTo(x, y);
    }

    /// @brief As `ScrollTo`, choosing the snap position by @p snapPointSelectionMethod.
    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scrollto
    void ScrollTo(const ScrollToOptions &options,
                  ScrollSnapPointSelectionMethod snapPointSelectionMethod) const noexcept;

    /// @brief Scrolls the viewport by @p options' offsets, in CSS pixels.
    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scrollby
    void ScrollBy(const ScrollToOptions &options = {}) const noexcept;

    /// @see https://drafts.csswg.org/cssom-view/#dom-window-scrollby
    void ScrollBy(double x, double y) const noexcept;

    /// @brief Device pixels per CSS pixel, with the page zoom.
    /// @see https://drafts.csswg.org/cssom-view/#dom-window-devicepixelratio
    KRYS_NODISCARD double DevicePixelRatio() const noexcept;

#pragma endregion

#pragma region Window (Selection API extensions) - https://w3c.github.io/selection-api/#extensions-to-window-interface

    /// @brief The document's selection, while the window's document is its frame's.
    /// @see https://w3c.github.io/selection-api/#dom-window-getselection
    KRYS_NODISCARD Selection *GetSelection() const noexcept;

#pragma endregion

#pragma region GlobalEventHandlers Mixin - https://html.spec.whatwg.org/multipage/webappapis.html#globaleventhandlers

    KRYS_GLOBAL_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)

#pragma endregion

#pragma region WindowEventHandlers Mixin - https://html.spec.whatwg.org/multipage/webappapis.html#windoweventhandlers

    KRYS_WINDOW_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)

#pragma endregion

#pragma region WindowOrWorkerGlobalScope Mixin - https://html.spec.whatwg.org/multipage/webappapis.html#windoworworkerglobalscope

    /// @see https://html.spec.whatwg.org/multipage/timers-and-user-prompts.html#dom-queuemicrotask
    static void QueueMicrotask(Func<void()> &&callback) noexcept;

#pragma endregion

#pragma region AnimationFrameProvider Mixin - https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#animationframeprovider

    /// @brief Calls @p callback in the next rendering update, with its timestamp.
    /// @return The callback's handle, positive; 0 if the window has no document.
    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-animationframeprovider-requestanimationframe
    int32 RequestAnimationFrame(FrameRequestCallback &&callback) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#animationframeprovider-cancelanimationframe
    void CancelAnimationFrame(int32 handle) noexcept;

#pragma endregion

#pragma region The current browsing context - https://html.spec.whatwg.org/multipage/nav-history-apis.html#the-window-object

    /// @brief The window's close watchers.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#close-watcher-manager
    KRYS_NODISCARD html::CloseWatcherManager &GetCloseWatcherManager() const noexcept;

    /// @brief The window's close watcher manager, if it was made.
    KRYS_NODISCARD html::CloseWatcherManager *CloseWatcherManagerIfExists() const noexcept;

#pragma endregion

#pragma region Named access - https://html.spec.whatwg.org/multipage/nav-history-apis.html#named-access-on-the-window-object

    /// @brief The names `NamedItem` finds something for, in tree order.
    /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#named-access-on-the-window-object
    KRYS_NODISCARD List<DOMString> SupportedPropertyNames() const noexcept;

#pragma endregion

#pragma region CSSOM View - https://drafts.csswg.org/cssom-view/#extensions-to-the-window-interface

    /// @brief The window's visual viewport, if something asked for it.
    KRYS_NODISCARD VisualViewport *OptionalVisualViewport() const noexcept;

#pragma endregion

#pragma region User activation - https://html.spec.whatwg.org/multipage/interaction.html#tracking-user-activation

    /// @brief How long an activation is transient: 5s.
    KRYS_NODISCARD static DOMHighResTimeStamp TransientActivationDuration() noexcept
    {
      return 5s;
    }

    /// @brief The user activated the window just now (a press, a key): its activation notification.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#activation-notification
    void NotifyActivated() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#sticky-activation
    KRYS_NODISCARD bool HasStickyActivation() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#transient-activation
    KRYS_NODISCARD bool HasTransientActivation() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#history-action-activation
    KRYS_NODISCARD bool HasHistoryActionActivation() const noexcept;

    /// @return Whether there was a transient activation to consume.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#consume-user-activation
    bool ConsumeTransientActivation() noexcept;

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#consume-history-action-user-activation
    bool ConsumeHistoryActionUserActivation() noexcept;

#pragma endregion

#pragma region Clipboard API - https://w3c.github.io/clipboard-apis/#navigator-interface

    /// @brief The window's clipboard, which reads and writes the system clipboard when asked; null while the
    /// window has no document.
    /// @note The specification has it on the navigator (`navigator.clipboard`), which there isn't one of
    /// (DIFFERENCES.md).
    /// @see https://w3c.github.io/clipboard-apis/#h-navigator-clipboard
    KRYS_NODISCARD web::Clipboard *GetClipboard() const noexcept;

#pragma endregion

    /// @brief The frame showing the window's document (its navigable), if any.
    KRYS_NODISCARD web::Frame *Frame() const noexcept;

    /// @brief Whether the window's document is the one its frame shows.
    KRYS_NODISCARD bool IsCurrentlyDisplayedInFrame() const noexcept;

    /// @brief The window's custom element registry, made with the window and given to its document.
    KRYS_NODISCARD html::CustomElementRegistry &EnsureCustomElementRegistry() noexcept;

    /// @brief Calls @p function with each window that exists.
    static void ForEachWindow(const Func<void(web::Window &)> &function) noexcept;

    /// @brief Milliseconds since the window's time origin, in the host's time.
    /// @see https://w3c.github.io/hr-time/#dfn-current-high-resolution-time
    KRYS_NODISCARD DOMHighResTimeStamp NowTimestamp() const noexcept;

    /// @brief The host's time as the window was made, which timestamps count from.
    KRYS_NODISCARD MonotonicTime::duration TimeOrigin() const noexcept
    {
      return _timeOrigin;
    }

    /// @brief Freezes the timestamp for the rendering update in progress: its steps all see the same time.
    void FreezeNowTimestamp() noexcept;

    void UnfreezeNowTimestamp() noexcept;

    /// @brief The frozen timestamp during a rendering update; the current one otherwise.
    KRYS_NODISCARD DOMHighResTimeStamp FrozenNowTimestamp() const noexcept;

  protected:
    void DidAddEventListener(const EventListener &listener) noexcept final;

  private:
    /// @brief Whether @p element is a named object of the window with the name @p name.
    KRYS_NODISCARD static bool IsNamedObject(const Element &element, DOMStringView name) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::Window)
  static bool IsType(const krys::web::EventTarget &target) noexcept
  {
    return target.IsWindow();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
