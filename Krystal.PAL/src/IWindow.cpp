#include "Krystal.PAL/IWindow.hpp"

namespace krys::pal
{
  void WindowListener::OnMouseMove(WindowHandle, float, float, float, float, KeyModifiers) noexcept
  {
  }

  void WindowListener::OnLockedMouseMove(WindowHandle, float, float, float, float, KeyModifiers) noexcept
  {
  }

  void WindowListener::OnMouseButton(WindowHandle, MouseButton, MouseButtonState, KeyModifiers) noexcept
  {
  }

  void WindowListener::OnMouseScroll(WindowHandle, float, float, float, float, KeyModifiers) noexcept
  {
  }

  void WindowListener::OnTouchpadPan(WindowHandle, const TouchpadPanInput &) noexcept
  {
  }

  void WindowListener::OnPointer(WindowHandle, const PointerInput &) noexcept
  {
  }

  void WindowListener::OnKey(WindowHandle, Key, KeyState, KeyModifiers, const KeyText &) noexcept
  {
  }

  void WindowListener::OnText(WindowHandle, const utf8_string &) noexcept
  {
  }

  void WindowListener::OnComposition(WindowHandle, const CompositionInput &) noexcept
  {
  }

  void WindowListener::OnClose(WindowHandle) noexcept
  {
  }

  void WindowListener::OnResize(WindowHandle, uint32, uint32) noexcept
  {
  }

  void WindowListener::OnMinimise(WindowHandle) noexcept
  {
  }

  void WindowListener::OnRestore(WindowHandle) noexcept
  {
  }

  void WindowListener::OnDPIChange(WindowHandle, uint32) noexcept
  {
  }

  void WindowListener::OnFocusChange(WindowHandle, bool) noexcept
  {
  }

  void WindowListener::OnDisplayChange(WindowHandle) noexcept
  {
  }

  void WindowListener::OnDrag(WindowHandle, const DragInput &) noexcept
  {
  }

  void WindowListener::OnClipboardChange(WindowHandle) noexcept
  {
  }
}
