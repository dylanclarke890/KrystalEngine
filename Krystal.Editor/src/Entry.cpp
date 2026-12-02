#include "Krystal.Core/Detection/OS.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Editor/Editor.hpp"

#if KRYS_OS(WINDOWS)
  #define WIN32_LEAN_AND_MEAN
  #define NOGDICAPMASKS
  #define NOVIRTUALKEYCODES
  #define NOWINMESSAGES
  #define NOWINSTYLES
  #define NOSYSMETRICS
  #define NOMENUS
  #define NOICONS
  #define NOKEYSTATES
  #define NOSYSCOMMANDS
  #define NORASTEROPS
  #define NOSHOWWINDOW
  #define OEMRESOURCE
  #define NOATOM
  #define NOCLIPBOARD
  #define NOCOLOR
  #define NOCTLMGR
  #define NODRAWTEXT
  #define NOKERNEL
  #define NONLS
  #define NOMEMMGR
  #define NOMETAFILE
  #define NOMINMAX
  #define NOMSG
  #define NOOPENFILE
  #define NOSCROLL
  #define NOSERVICE
  #define NOSOUND
  #define NOTEXTMETRIC
  #define NOWH
  #define NOWINOFFSETS
  #define NOCOMM
  #define NOKANJI
  #define NOHELP
  #define NOPROFILER
  #define NODEFERWINDOWPOS
  #define NOMCX
  #define NOGDI
// We need these for MessageBox
// #define NOMB
// #define NOUSER
  #include <windows.h>
#endif

int main(int argc, char **argv)
{
  using namespace krys;

  ApplicationSettings settings {};
  settings.Name = "Krystal Editor";

  settings.WindowSettings = {};
  settings.WindowSettings.Title = "Krystal Editor";
  settings.WindowSettings.VSync = false;
  settings.WindowSettings.Size = {1'280, 720};
  settings.WindowSettings.SizeBounds = {.Resizable = true};
  settings.WindowInputs = {pal::WindowInputFlag::Pointers, pal::WindowInputFlag::TouchpadPans,
                           pal::WindowInputFlag::Composition, pal::WindowInputFlag::Drops,
                           pal::WindowInputFlag::ClipboardChanges};

  auto result = CreateApplication<Editor>(argc, argv, settings);
  if (!result.has_value())
  {
#if KRYS_OS(WINDOWS)
    ::MessageBoxA(nullptr, result.error().c_str(), nullptr, MB_OK | MB_ICONERROR | MB_DEFAULT_DESKTOP_ONLY);
#endif
    return -1;
  }

  UniquePtr<Editor> editor = ::krys::move(result.value());
  editor->Run();

  return 0;
}
