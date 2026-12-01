#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Web/Dom/Events/EventPathItem.hpp"
#include "Krystal.Web/Dom/Events/EventTarget.hpp"
#include "Krystal.Web/Dom/Types/DOMHighResTimeStamp.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"

namespace krys::web::dom
{
  class EventDispatcher;
  class EventFactory;

  /// @see https://dom.spec.whatwg.org/#dom-event-eventphase
  enum class EventPhaseType : uint8
  {
    /// @see https://dom.spec.whatwg.org/#dom-event-none
    NONE = 0,
    /// @see https://dom.spec.whatwg.org/#dom-event-capturing_phase
    CAPTURING_PHASE = 1,
    /// @see https://dom.spec.whatwg.org/#dom-event-at_target
    AT_TARGET = 2,
    /// @see https://dom.spec.whatwg.org/#dom-event-bubbling_phase
    BUBBLING_PHASE = 3,
  };

  consteval EventPhaseType MaxEnumValue(EventPhaseType) noexcept
  {
    return EventPhaseType::BUBBLING_PHASE;
  }
}

namespace krys::web
{
  class Document;
  class EventTarget;
  class ShadowRoot;

  /// @see https://dom.spec.whatwg.org/#dictdef-eventinit
  struct EventInit
  {
    bool Bubbles {false};
    bool Cancelable {false};
    bool Composed {false};
  };

  /// @see https://dom.spec.whatwg.org/#concept-event
  /// @see https://dom.spec.whatwg.org/#interface-event
  class Event : public RefCounted<Event>
  {
    friend class web::Document;
    friend class dom::EventDispatcher;
    friend class dom::EventFactory;
    friend class web::ShadowRoot;
    friend class EventTarget;

  protected:
    Event() noexcept = default;

  protected:
    /// @see https://dom.spec.whatwg.org/#dom-event-type
    DOMStringAtom _type;
    /// @see https://dom.spec.whatwg.org/#event-target
    RefPtr<EventTarget> _target {nullptr};
    /// @see https://dom.spec.whatwg.org/#dom-event-currenttarget
    RefPtr<EventTarget> _currentTarget {nullptr};
    /// @brief When the event was created, in the host's monotonic time; `TimeStampForBindings` makes it
    /// relative to a window's time origin.
    MonotonicTime::duration _createTime {};
    /// @see https://dom.spec.whatwg.org/#event-path
    List<dom::EventPathItem> _path;
    dom::EventPhaseType _eventPhase : EnumBitWidth<dom::EventPhaseType> {dom::EventPhaseType::NONE};
    /// @see https://dom.spec.whatwg.org/#dom-event-istrusted
    bool _isTrusted : 1 {false};
    /// @see https://dom.spec.whatwg.org/#dom-event-bubbles
    bool _bubbles : 1 {false};
    /// @see https://dom.spec.whatwg.org/#dom-event-cancelable
    bool _cancellable : 1 {false};
    /// @see https://dom.spec.whatwg.org/#stop-propagation-flag
    bool _stopPropagation : 1 {false};
    /// @see https://dom.spec.whatwg.org/#stop-immediate-propagation-flag
    bool _stopImmediatePropagation : 1 {false};
    /// @see https://dom.spec.whatwg.org/#canceled-flag
    bool _canceled : 1 {false};
    /// @see https://dom.spec.whatwg.org/#in-passive-listener-flag
    bool _inPassiveListener : 1 {false};
    /// @see https://dom.spec.whatwg.org/#composed-flag
    bool _composed : 1 {false};
    /// @see https://dom.spec.whatwg.org/#initialized-flag
    bool _initialized : 1 {false};
    /// @see https://dom.spec.whatwg.org/#dispatch-flag
    bool _dispatched : 1 {false};
    /// @brief Set once a default event handler has acted on the event.
    bool _defaultHandled : 1 {false};
    /// @brief Set when no default event handler should act on the event at all.
    bool _isDefaultEventHandlerIgnored : 1 {false};
    /// @brief See `UnderlyingEvent`.
    RefPtr<Event> _underlyingEvent;
    /// @brief The relatedTarget an event without its own (a mouse or focus event's) was fired with.
    /// @see https://dom.spec.whatwg.org/#event-relatedtarget
    RefPtr<EventTarget> _relatedTarget;

  public:
    /// @brief The dictionary its constructor takes.
    using dictionary_type = EventInit;

    virtual ~Event() noexcept = default;

    /// @note A derived interface's constructor initializes its own dictionary members and runs its event
    /// constructing steps.
    /// @see https://dom.spec.whatwg.org/#dom-event-event
    /// @see https://dom.spec.whatwg.org/#concept-event-constructor
    /// @see https://dom.spec.whatwg.org/#inner-event-creation-steps
    /// @see https://dom.spec.whatwg.org/#concept-event-constructor-ext
    Event(DOMStringAtom type, const EventInit &eventInitDict = {}) noexcept;

#pragma region Event - https://dom.spec.whatwg.org/#event

    /// @see https://dom.spec.whatwg.org/#dom-event-type
    KRYS_NODISCARD const DOMStringAtom &Type() const noexcept KRYS_LIFETIME_BOUND
    {
      return _type;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-target
    KRYS_NODISCARD RefPtr<EventTarget> Target() const noexcept
    {
      return _target;
    }

    /// @brief Sets the event's target, telling the event if it's a new one.
    /// @see https://dom.spec.whatwg.org/#dom-event-target
    void SetTarget(RefPtr<EventTarget> target) noexcept;

    /// @note Legacy.
    /// @see https://dom.spec.whatwg.org/#dom-event-srcelement
    KRYS_NODISCARD RefPtr<EventTarget> SrcElement() const noexcept
    {
      return _target;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-currenttarget
    KRYS_NODISCARD RefPtr<EventTarget> CurrentTarget() const noexcept
    {
      return _currentTarget;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-composedpath
    KRYS_NODISCARD List<Ref<EventTarget>> ComposedPath() const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-event-eventphase
    KRYS_NODISCARD dom::EventPhaseType EventPhase() const noexcept
    {
      return _eventPhase;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-stoppropagation
    void StopPropagation() noexcept
    {
      _stopPropagation = true;
    }

    /// @note Legacy.
    /// @see https://dom.spec.whatwg.org/#dom-event-cancelbubble
    KRYS_NODISCARD bool CancelBubble() const noexcept
    {
      return _stopPropagation;
    }

    /// @note Legacy.
    /// @see https://dom.spec.whatwg.org/#dom-event-cancelbubble
    void CancelBubble(bool cancel) noexcept
    {
      if (cancel)
      {
        StopPropagation();
      }
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-stopimmediatepropagation
    void StopImmediatePropagation() noexcept
    {
      _stopPropagation = true;
      _stopImmediatePropagation = true;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-bubbles
    KRYS_NODISCARD bool Bubbles() const noexcept
    {
      return _bubbles;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-cancelable
    KRYS_NODISCARD bool Cancelable() const noexcept
    {
      return _cancellable;
    }

    /// @note Legacy.
    /// @see https://dom.spec.whatwg.org/#dom-event-returnvalue
    KRYS_NODISCARD bool ReturnValue() const noexcept
    {
      return !_canceled;
    }

    /// @note Legacy.
    /// @see https://dom.spec.whatwg.org/#dom-event-returnvalue
    void ReturnValue(bool returnValue) noexcept
    {
      if (!returnValue)
      {
        SetCanceledFlag(*this);
      }
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-preventdefault
    void PreventDefault() noexcept
    {
      SetCanceledFlag(*this);
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-defaultprevented
    KRYS_NODISCARD bool DefaultPrevented() const noexcept
    {
      return _canceled;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-composed
    KRYS_NODISCARD bool Composed() const noexcept
    {
      return _composed;
    }

    /// @see https://dom.spec.whatwg.org/#dom-event-istrusted
    KRYS_NODISCARD bool IsTrusted() const noexcept
    {
      return _isTrusted;
    }

    /// @brief When the event was created, in the host's time.
    /// @see https://dom.spec.whatwg.org/#dom-event-timestamp
    KRYS_NODISCARD MonotonicTime::duration TimeStamp() const noexcept
    {
      return _createTime;
    }

    /// @brief The event's creation time in milliseconds since the time origin of @p document's window; 0 if
    /// it has none.
    /// @see https://dom.spec.whatwg.org/#dom-event-timestamp
    KRYS_NODISCARD DOMHighResTimeStamp TimeStampForBindings(const Document &document) const noexcept;

    /// @note Legacy.
    /// @see https://dom.spec.whatwg.org/#dom-event-initevent
    void InitEvent(DOMStringAtom type, bool bubbles = false, bool cancelable = false) noexcept;

#pragma endregion

    /// @brief A trusted event of type @p type, for the user agent to dispatch.
    KRYS_NODISCARD static Ref<Event> Create(const DOMStringAtom &type, bool canBubble, bool isCancelable,
                                            bool isComposed = false) noexcept;

    /// @brief Whether the event is being dispatched (its dispatch flag).
    KRYS_NODISCARD bool IsBeingDispatched() const noexcept
    {
      return _dispatched;
    }

    /// @brief Whether a node's default event handler has handled the event, so no more of them run.
    KRYS_NODISCARD bool DefaultHandled() const noexcept
    {
      return _defaultHandled;
    }

    /// @brief Marks the event handled, so the default event handlers of the nodes further along its path
    /// leave it alone.
    void SetDefaultHandled() noexcept
    {
      _defaultHandled = true;
    }

    /// @brief Keeps every default event handler from running for the event, as for a key an input method
    /// handled.
    void SetIsDefaultEventHandlerIgnored() noexcept
    {
      _isDefaultEventHandlerIgnored = true;
    }

    /// @brief The event this one was made for, such as the keypress a simulated click stands in for.
    KRYS_NODISCARD Event *UnderlyingEvent() const noexcept
    {
      return _underlyingEvent.get();
    }

    /// @brief Sets the event this one was made for; ignored if this event is already in @p underlyingEvent's
    /// chain, which would make the chain a loop.
    void SetUnderlyingEvent(Event *underlyingEvent) noexcept;

  protected:
    /// @see https://dom.spec.whatwg.org/#event-relatedtarget
    virtual RefPtr<EventTarget> RelatedTarget() const noexcept
    {
      return _relatedTarget;
    }

    /// @see https://dom.spec.whatwg.org/#event-relatedtarget
    virtual void RelatedTarget(EventTarget *relatedTarget) noexcept
    {
      _relatedTarget = ShareRefPtr(relatedTarget);
    }

    /// @see https://dom.spec.whatwg.org/#event-touch-target-list
    virtual List<Ref<EventTarget>> TouchTargetList() const noexcept
    {
      return {};
    }

    /// @see https://dom.spec.whatwg.org/#event-touch-target-list
    virtual void TouchTargetList(const List<Ref<EventTarget>> &touchTargets) const noexcept
    {
      (void)touchTargets;
    }

    /// @brief Called when the event's target changes to another target (not when it's cleared).
    virtual void ReceivedTarget() noexcept
    {
    }

  public:
#pragma region Type Checks

    KRYS_NODISCARD virtual bool IsUIEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsAnimationEvent() const noexcept
    {
      return false;
    }

    /// @brief What identifies the type of a `CustomEvent`'s detail, or null if this isn't a `CustomEvent`.
    KRYS_NODISCARD virtual const void *CustomEventDetailType() const noexcept
    {
      return nullptr;
    }

    KRYS_NODISCARD virtual bool IsMouseEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsKeyboardEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsFocusEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsWheelEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsPointerEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsTouchEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsClipboardEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsClipboardChangeEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsDragEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsInputEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsTextEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsCompositionEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsSubmitEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsFormDataEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsPageTransitionEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsPromiseRejectionEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsBeforeTextInsertedEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsToggleEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsCommandEvent() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsContentVisibilityAutoStateChangeEvent() const noexcept
    {
      return false;
    }

#pragma endregion

  protected:
    /// @see https://dom.spec.whatwg.org/#concept-event-initialize
    static void Initialize(Event &event, DOMStringAtom type, bool bubbles, bool cancelable) noexcept;

    /// @see https://dom.spec.whatwg.org/#set-the-canceled-flag
    static void SetCanceledFlag(Event &event) noexcept
    {
      if (event._cancellable && !event._inPassiveListener)
      {
        event._canceled = true;
      }
    }
  };
}
