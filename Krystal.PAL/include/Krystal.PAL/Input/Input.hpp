#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.PAL/Input/Gamepad.hpp"
#include "Krystal.PAL/Input/Keyboard.hpp"
#include "Krystal.PAL/Input/Mouse.hpp"
#include "Krystal.PAL/IWindow.hpp"

namespace krys::pal
{
  class Input
  {
  private:
    Keyboard _keyboard;
    Mouse _mouse;
    GamepadListener *_gamepadListener;
    UniquePtr<GamepadBackend> _gamepadBackend;
    /// @brief The pad in each of the backend's slots.
    List<Gamepad> _gamepads;
    /// @brief When the empty slots were last checked for pads, which is slow, so done once a second.
    Maybe<nanoseconds> _lastGamepadScan;

  public:
    /// @brief How often empty gamepad slots are checked for a pad.
    constexpr static nanoseconds GamepadScanInterval {1'000'000'000.0};

    /// @param gamepadListener Told of the gamepads' connections, presses and releases, or null.
    /// @param gamepads Where gamepads are read from: the platform's backend unless given one (or null for no
    /// gamepads).
    explicit Input(GamepadListener *gamepadListener,
                   UniquePtr<GamepadBackend> gamepads = CreateGamepadBackend()) noexcept;

    ~Input() noexcept = default;

    /// @brief Starts a frame: the last frame's presses and releases become held and released states, and the
    /// gamepads are read (telling the gamepad listener of their connections, presses and releases).
    void BeginFrame() noexcept;

    const Keyboard &GetKeyboard() const noexcept;

    const Mouse &GetMouse() const noexcept;

    /// @brief Each gamepad slot's state, by slot.
    KRYS_NODISCARD Span<const Gamepad> GetGamepads() const noexcept;

    /// @brief Sets the rumble motors' strengths, from 0 to 1, of the pad in @p slot, until they're set again.
    /// @return Whether there's a pad there that took them.
    bool SetGamepadRumble(uint32 slot, float strong, float weak) noexcept;

    // The host tracks what its window reports through these.
    void TrackKey(Key key, KeyState state) noexcept;

    void TrackMouseButton(MouseButton button, MouseButtonState state) noexcept;

    void TrackMouseMove(float deltaX, float deltaY, float clientX, float clientY) noexcept;

    /// @brief The device's movement while the pointer is locked: the cursor doesn't move.
    void TrackLockedMouseMove(float rawDeltaX, float rawDeltaY) noexcept;

    void TrackMouseScroll(float deltaX, float deltaY, float clientX, float clientY) noexcept;

    void TrackCursor(float clientX, float clientY) noexcept;

  private:
    void PollGamepads() noexcept;
  };
}
