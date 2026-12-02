#pragma once

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Expected.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Utils/NativeHandle.hpp"
#include "Krystal.PAL/Accessibility.hpp"
#include "Krystal.PAL/CursorShapes.hpp"
#include "Krystal.PAL/Display.hpp"
#include "Krystal.PAL/DragAndDrop.hpp"
#include "Krystal.PAL/Input/KeyModifiers.hpp"
#include "Krystal.PAL/Input/Keys.hpp"
#include "Krystal.PAL/Input/MouseButtons.hpp"
#include "Krystal.PAL/Input/Pointer.hpp"
#include "Krystal.PAL/Input/TextInput.hpp"
#include "Krystal.PAL/Input/TouchpadPan.hpp"

namespace krys::pal
{
  class IWindow;
  struct WindowSettings;

  Expected<UniquePtr<IWindow>> CreateWindow(const WindowSettings &settings) noexcept;

  struct WindowSize
  {
    uint32 Width {800}, Height {600};
  };

  /// @brief A point on the screen, in its pixels.
  struct WindowPosition
  {
    int32 X {0}, Y {0};
  };

  struct WindowSizeBounds
  {
    /// @brief Whether the window can be resized. If false, Min and Max are ignored.
    bool Resizable {true};

    /// @brief The minimum size of the window.
    WindowSize Min {100, 100};

    /// @brief The maximum size of the window.
    WindowSize Max {1'920, 1'080};
  };

  struct WindowSettings
  {
    /// @brief The title of the window.
    string Title;

    /// @brief The size of the window's client area, at 96 DPI: the window is made that size scaled for its
    /// monitor's DPI (`GetSize()` has its size in pixels).
    WindowSize Size {800, 600};

    /// @brief The bounds for the window size.
    WindowSizeBounds SizeBounds {};

    bool Visible {true};

    /// @brief The initial vsync state.
    bool VSync {true};
  };

  using WindowHandle = NativeHandle;

  /// @brief Input a window takes only from a listener that handles it; without it, the window falls back as
  /// each says.
  enum class WindowInputFlag : uint8
  {
    /// @brief Pens and touches, as `WindowListener::OnPointer`; without it, the system turns them into mouse
    /// input.
    Pointers,
    /// @brief A precision touchpad's pans, as `WindowListener::OnTouchpadPan`; without it (or where the
    /// system can't report them), they come as `WindowListener::OnMouseScroll`.
    TouchpadPans,
    /// @brief The input method's composition, as `WindowListener::OnComposition`, which the host shows;
    /// without it, the input method shows its own composition window, and its result comes as
    /// `WindowListener::OnText`.
    Composition,
    /// @brief Drags from other applications, as `WindowListener::OnDrag`; without it, the window takes no
    /// drops.
    Drops,
    /// @brief Changes to the system clipboard, as `WindowListener::OnClipboardChange`; without it, the window
    /// doesn't listen for them.
    ClipboardChanges,
  };

  consteval WindowInputFlag MaxEnumValue(WindowInputFlag) noexcept
  {
    return WindowInputFlag::ClipboardChanges;
  }

  using WindowInputFlags = EnumSet<WindowInputFlag>;

  /// @brief What happens to a window, as it happens: the window calls its listener from its message handling.
  /// Each method does nothing unless overridden.
  class WindowListener
  {
  public:
    virtual ~WindowListener() noexcept = default;

    /// @brief The mouse moved by (@p deltaX, @p deltaY) to (@p clientX, @p clientY) in client space.
    virtual void OnMouseMove(WindowHandle window, float deltaX, float deltaY, float clientX, float clientY,
                             KeyModifiers modifiers) noexcept;

    /// @brief The mouse moved while the pointer is locked, in place of `OnMouseMove`: the cursor's movement
    /// (with the system's acceleration), then the device's own (without it).
    virtual void OnLockedMouseMove(WindowHandle window, float deltaX, float deltaY, float rawDeltaX,
                                   float rawDeltaY, KeyModifiers modifiers) noexcept;

    virtual void OnMouseButton(WindowHandle window, MouseButton button, MouseButtonState state,
                               KeyModifiers modifiers) noexcept;

    /// @brief The wheel turned, in notches (fractions of one from touchpads and smooth wheels): positive is
    /// away from the user, or to the right; with the cursor's position in client space.
    virtual void OnMouseScroll(WindowHandle window, float deltaX, float deltaY, float clientX, float clientY,
                               KeyModifiers modifiers) noexcept;

    /// @brief A step of a precision touchpad's two-finger pan (with `WindowInputFlag::TouchpadPans`).
    virtual void OnTouchpadPan(WindowHandle window, const TouchpadPanInput &input) noexcept;

    /// @brief A pen's or a touch's input (with `WindowInputFlag::Pointers`); the mouse comes as the mouse
    /// methods.
    virtual void OnPointer(WindowHandle window, const PointerInput &input) noexcept;

    virtual void OnKey(WindowHandle window, Key key, KeyState state, KeyModifiers modifiers,
                       const KeyText &text) noexcept;

    /// @brief Characters typed without a key press (the emoji panel, Alt and a keypad code, an input method's
    /// result outside a composition), without control characters.
    virtual void OnText(WindowHandle window, const utf8_string &text) noexcept;

    /// @brief A change to the text an input method composes (with `WindowInputFlag::Composition`).
    virtual void OnComposition(WindowHandle window, const CompositionInput &input) noexcept;

    virtual void OnClose(WindowHandle window) noexcept;

    /// @brief The client area's new size, in pixels.
    virtual void OnResize(WindowHandle window, uint32 width, uint32 height) noexcept;

    virtual void OnMinimise(WindowHandle window) noexcept;

    virtual void OnRestore(WindowHandle window) noexcept;

    virtual void OnDPIChange(WindowHandle window, uint32 dpi) noexcept;

    /// @brief The window gained (true) or lost (false) keyboard focus.
    virtual void OnFocusChange(WindowHandle window, bool focused) noexcept;

    /// @brief The window moved to another display, or its display's settings changed: what
    /// `IWindow::DisplayRefreshRate()` and `IWindow::GetDisplayColour()` say may have changed.
    virtual void OnDisplayChange(WindowHandle window) noexcept;

    /// @brief A drag from another application came over the window, moved, left or dropped (with
    /// `WindowInputFlag::Drops`); the listener answers with `IWindow::SetDropOperation()`.
    virtual void OnDrag(WindowHandle window, const DragInput &input) noexcept;

    /// @brief The system clipboard's contents changed, whichever application changed them (this one too;
    /// with `WindowInputFlag::ClipboardChanges`).
    virtual void OnClipboardChange(WindowHandle window) noexcept;
  };

  class IWindow
  {
  protected:
    IWindow() noexcept = default;

  public:
    virtual ~IWindow() noexcept = default;

    KRYS_NODISCARD virtual WindowHandle GetWindowHandle() const noexcept = 0;

    virtual void ProcessMessages() noexcept = 0;

    virtual void SetTitle(const string &title) noexcept = 0;

    KRYS_NODISCARD virtual const string &GetTitle() const noexcept = 0;

    KRYS_NODISCARD virtual WindowSize GetSize() const noexcept = 0;

    /// @brief Where the client area's top-left corner is on the screen.
    KRYS_NODISCARD virtual WindowPosition ClientOriginOnScreen() const noexcept = 0;

    /// @brief The refresh rate of the display the window is on, in hertz, or null if the system doesn't say.
    KRYS_NODISCARD virtual Maybe<uint32> DisplayRefreshRate() const noexcept = 0;

    /// @brief What colours the display the window is on shows: its gamut and whether it's showing high
    /// dynamic range.
    KRYS_NODISCARD virtual DisplayColour GetDisplayColour() const noexcept = 0;

    virtual void Show() noexcept = 0;

    virtual void Hide() noexcept = 0;

    /// @brief Sets the listener told what happens to the window (null for none), and which of the optional
    /// inputs it handles.
    virtual void SetListener(WindowListener *listener, WindowInputFlags inputs) noexcept = 0;

    /// @brief Sets the cursor shown while the mouse is over the window's client area; it changes at once if
    /// the mouse is there now.
    virtual void SetCursor(CursorShape cursor) noexcept = 0;

    /// @brief Shows @p image as the cursor, as `SetCursor` does a system one, until a cursor is set again.
    virtual void SetCursorImage(Ref<CursorImage> image) noexcept = 0;

    /// @brief The system cursor last set; an image set since shows in its place.
    KRYS_NODISCARD virtual CursorShape GetCursor() const noexcept = 0;

    /// @brief The image shown as the cursor, or null for a system cursor.
    KRYS_NODISCARD virtual CursorImage *GetCursorImage() const noexcept = 0;

    /// @brief Locks the pointer (@p locked) or unlocks it: while it's locked, the cursor is hidden and kept
    /// in the window, and the mouse's moves come as `OnLockedMouseMove`; unlocking puts the cursor back where
    /// it was. The window unlocks it when it loses focus.
    /// @return Whether the pointer is now as asked: a window without focus can't lock it.
    virtual bool SetPointerLocked(bool locked) noexcept = 0;

    KRYS_NODISCARD virtual bool IsPointerLocked() const noexcept = 0;

    /// @brief Turns the input method on (@p enabled), for when what has the focus takes text, or off, which
    /// cancels its composition. It starts off, so key presses go to the window as they are.
    virtual void SetTextInputEnabled(bool enabled) noexcept = 0;

    KRYS_NODISCARD virtual bool IsTextInputEnabled() const noexcept = 0;

    /// @brief Sets where the text being composed is (or the caret, without a composition), so the input
    /// method's windows are placed by it and keep clear of it.
    virtual void SetTextInputRect(const TextInputRect &rect) noexcept = 0;

    /// @brief Asks the input method to commit its composition, as the host's focus moved: the result comes
    /// as `OnComposition`, usually before this returns.
    virtual void CompleteComposition() noexcept = 0;

    /// @brief Asks the input method to drop its composition, as the host dropped its own: nothing more is
    /// reported for it.
    virtual void CancelComposition() noexcept = 0;

    /// @brief Sets what a drop of the drag over the window would do where the cursor is, as the host answers
    /// the drag's input (none until it does, and after the drag leaves or drops): the drag's source hears it
    /// at the drag's next move, and at the drop. A drop is reported only if the last answer was an operation.
    virtual void SetDropOperation(Maybe<DropOperation> operation) noexcept = 0;

    /// @brief Sets the tree the window exposes to assistive technology (null for none, the default), which
    /// the window asks about only when assistive technology does. The host keeps it alive while it's set.
    virtual void SetAccessibilityTree(IAccessibilityTree *tree) noexcept = 0;

    /// @brief Whether assistive technology has asked for the window's accessibility tree, so the host's
    /// events reach it.
    KRYS_NODISCARD virtual bool IsAccessibilityActive() const noexcept = 0;

    /// @brief Tells assistive technology @p event happened to @p node.
    virtual void RaiseAccessibilityEvent(AccessibilityNodeId node, AccessibilityEvent event) noexcept = 0;

    /// @brief Tells assistive technology @p text was inserted into or deleted from @p node's text at
    /// @p offset (in bytes of its UTF-8 text).
    virtual void RaiseAccessibilityTextChange(AccessibilityNodeId node, AccessibilityTextChange change,
                                              uint64 offset, utf8_stringview text) noexcept = 0;

    /// @brief Tells the window @p node left the tree, so it lets go of what it made for it.
    virtual void AccessibilityNodeRemoved(AccessibilityNodeId node) noexcept = 0;
  };
}
