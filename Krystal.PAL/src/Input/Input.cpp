#include "Krystal.PAL/Input/Input.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"

namespace krys::pal
{
  void GamepadListener::OnGamepadConnection(uint32, bool) noexcept
  {
  }

  void GamepadListener::OnGamepadButton(uint32, GamepadButton, GamepadButtonState) noexcept
  {
  }

  Input::Input(GamepadListener *gamepadListener, UniquePtr<GamepadBackend> gamepads) noexcept
      : _gamepadListener(gamepadListener), _gamepadBackend(krys::move(gamepads))
  {
    if (_gamepadBackend)
    {
      _gamepads.resize(_gamepadBackend->SlotCount());
      for (uint32 slot = 0; slot < _gamepads.size(); ++slot)
      {
        _gamepads[slot]._slot = slot;
      }
    }
  }

  Span<const Gamepad> Input::GetGamepads() const noexcept
  {
    return _gamepads;
  }

  bool Input::SetGamepadRumble(uint32 slot, float strong, float weak) noexcept
  {
    if (!_gamepadBackend || slot >= _gamepads.size() || !_gamepads[slot]._connected)
    {
      return false;
    }
    return _gamepadBackend->SetRumble(slot, strong, weak);
  }

  const Keyboard &Input::GetKeyboard() const noexcept
  {
    return _keyboard;
  }

  const Mouse &Input::GetMouse() const noexcept
  {
    return _mouse;
  }

  void Input::BeginFrame() noexcept
  {
    _mouse._deltaX = 0;
    _mouse._deltaY = 0;
    _mouse._scrollDelta = 0;
    _mouse._horizontalScrollDelta = 0;
    _mouse._held |= _mouse._pressed;
    _mouse._held.Remove(_mouse._released);
    _mouse._pressed = {};
    _mouse._released = {};

    for (const auto &key : _keyboard._pressed)
    {
      _keyboard._held.emplace(key);
    }

    for (const auto &key : _keyboard._released)
    {
      _keyboard._held.erase(key);
    }

    _keyboard._pressed.clear();
    _keyboard._released.clear();

    for (auto &pad : _gamepads)
    {
      pad._held.Add(pad._pressed);
      pad._held.Remove(pad._released);
      pad._pressed = {};
      pad._released = {};
    }
    PollGamepads();
  }

  void Input::PollGamepads() noexcept
  {
    if (!_gamepadBackend)
    {
      return;
    }

    auto now = nanoseconds(MonotonicTime::Now());
    bool scan = !_lastGamepadScan || now - *_lastGamepadScan >= GamepadScanInterval;
    if (scan)
    {
      _lastGamepadScan = now;
    }

    for (auto &pad : _gamepads)
    {
      if (!pad._connected && !scan)
      {
        continue;
      }

      auto reading = _gamepadBackend->Read(pad._slot);
      if (!reading)
      {
        if (pad._connected)
        {
          // A pad that goes away lets go of its buttons, without events for them.
          auto slot = pad._slot;
          pad = Gamepad();
          pad._slot = slot;
          if (_gamepadListener)
          {
            _gamepadListener->OnGamepadConnection(slot, false);
          }
        }
        continue;
      }

      bool connected = !pad._connected;
      if (connected)
      {
        pad._connected = true;
        pad._name = _gamepadBackend->Name(pad._slot);
        if (_gamepadListener)
        {
          _gamepadListener->OnGamepadConnection(pad._slot, true);
        }
      }
      if (connected || reading->PacketNumber != pad._packetNumber)
      {
        pad._packetNumber = reading->PacketNumber;
        pad._lastChanged = now;
      }

      pad._buttons = reading->Buttons;
      pad._axes = reading->Axes;
      for (size_t i = 0; i < GamepadButtonCount; ++i)
      {
        auto button = static_cast<GamepadButton>(i);
        bool down = Gamepad::IsPressedValue(button, pad._buttons[i]);
        bool wasDown = pad._held.contains(button);
        if (down && !wasDown)
        {
          pad._pressed.Add(button);
          if (_gamepadListener)
          {
            _gamepadListener->OnGamepadButton(pad._slot, button, GamepadButtonState::Pressed);
          }
        }
        else if (!down && wasDown)
        {
          pad._released.Add(button);
          if (_gamepadListener)
          {
            _gamepadListener->OnGamepadButton(pad._slot, button, GamepadButtonState::Released);
          }
        }
      }
    }
  }

  void Input::TrackKey(Key key, KeyState state) noexcept
  {
    switch (state)
    {
      case KeyState::Pressed:  _keyboard._pressed.emplace(key); break;
      case KeyState::Held:     _keyboard._held.emplace(key); break;
      case KeyState::Released: _keyboard._released.emplace(key); break;
    }
  }

  void Input::TrackMouseButton(MouseButton button, MouseButtonState state) noexcept
  {
    switch (state)
    {
      case MouseButtonState::Pressed:  _mouse._pressed |= button; break;
      case MouseButtonState::Released: _mouse._released |= button; break;
    }
  }

  void Input::TrackMouseMove(float deltaX, float deltaY, float clientX, float clientY) noexcept
  {
    _mouse._deltaX += deltaX;
    _mouse._deltaY += deltaY;
    TrackCursor(clientX, clientY);
  }

  void Input::TrackLockedMouseMove(float rawDeltaX, float rawDeltaY) noexcept
  {
    _mouse._deltaX += rawDeltaX;
    _mouse._deltaY += rawDeltaY;
  }

  void Input::TrackMouseScroll(float deltaX, float deltaY, float clientX, float clientY) noexcept
  {
    _mouse._scrollDelta += deltaY;
    _mouse._horizontalScrollDelta += deltaX;
    TrackCursor(clientX, clientY);
  }

  void Input::TrackCursor(float clientX, float clientY) noexcept
  {
    _mouse._clientX = clientX;
    _mouse._clientY = clientY;
  }
}
