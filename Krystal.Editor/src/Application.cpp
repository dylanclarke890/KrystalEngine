#include "Krystal.Editor/Application.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/IO/Backends/NativeFileBackend.hpp"
#include "Krystal.Core/Maths/Random.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/Utils/ScopedProfiler.hpp"
#include "Krystal.PAL/Input/Input.hpp"
#include "Krystal.PAL/Platform.hpp"
#include <thread>
#include <utility>

namespace krys
{
  Application::Application(int argc, char **argv, const ApplicationSettings &settings)
      : _context(CreateUnique<ApplicationContext>())
  {
    pal::Initialise();
    Random::Initialise();

    CreateServices(argc, argv, settings);

    _context->Window->SetCallbacks(CreateWindowCallbacks());
  }

  Application::~Application() noexcept
  {
    // The jobs go first: what they post back to must still be there.
    _context->Jobs.reset();
    _context->Events.reset();
    _context->Input.reset();
    if (_context->Device)
    {
      _context->Device->Destroy(_context->Swapchain);
    }
    _context->Device.reset();
    _context->VFS.reset();
    _context->Window.reset();
    _context->Logger.reset();
    _context.reset();

    pal::Shutdown();
  }

  void Application::Run() noexcept
  {
    OnInit();
    {
      _running = true;

      nanoseconds elapsed {};
      nanoseconds accumulated {};
      while (_running)
      {
        const nanoseconds frameStart = MonotonicTime::Now();

        _context->Input->BeginFrame();
        _context->Window->ProcessMessages();
        _context->Events->DispatchAll();

        // Fixed update loop.
        const auto fixedUpdateSizeNs = nanoseconds(1s) / _context->Settings.PhysicsFramerate;
        const uint32 maxPhysicsSteps = _context->Settings.MaxPhysicsUpdatesPerFrame;
        {
          uint32 physicsStepCount = 0;
          while (accumulated >= fixedUpdateSizeNs && physicsStepCount < maxPhysicsSteps)
          {
            OnFixedUpdate(seconds(fixedUpdateSizeNs));
            accumulated -= fixedUpdateSizeNs;
            physicsStepCount++;
          }
        }

        // Per-frame update and render.
        {
          OnUpdate(seconds(elapsed));
          if (!_isWindowMinimised)
          {
            auto &device = *_context->Device;
            device.BeginFrame();
            auto &commands = device.GetCommandBuffer();
            OnRender(commands);
            device.Submit(commands);
            device.Present(_context->Swapchain);
            device.EndFrame();
          }
        }

        // We'll only manually cap the frame rate if vsync is disabled.
        if (!_context->Settings.WindowSettings.VSync)
        {
          ClampFramerate(frameStart, elapsed);
        }

        // Calculate the elapsed time since the last frame.
        elapsed = MonotonicTime::Now() - frameStart;
        accumulated = std::min(accumulated + elapsed,
                               fixedUpdateSizeNs * maxPhysicsSteps); // Cap to avoid spiral of death.

        // KRYS_LOG_INFO("Frame Time: {:.2f} ms", std::chrono::duration_cast<Milliseconds>(elapsed).count());
      }
    }
    OnShutdown();
  }

  void Application::Stop() noexcept
  {
    _running = false;
  }

  void Application::CreateServices(int argc, char **argv, const ApplicationSettings &settings)
  {
    krys_debug_assert(settings.PhysicsFramerate > 0);
    krys_debug_assert(settings.RenderFramerate > 0);
    krys_debug_assert(settings.MaxPhysicsUpdatesPerFrame > 0);

    _context->Settings = settings;
    _context->CommandLineArgs.resize(argc);
    std::transform(argv, argv + argc, _context->CommandLineArgs.begin(),
                   [](const char *arg) -> string { return arg; });

    auto logger = log::CreateLogger(_context->Settings.GlobalLoggerSettings);
    if (!logger.has_value())
    {
      throw std::runtime_error("Failed to create logger: " + logger.error());
    }
    _context->Logger = krys::move(logger.value());
    log::SetGlobalLogger(_context->Logger);

    _context->Events = CreateUnique<EventManager>();
    if (!_context->Events)
    {
      throw std::runtime_error("Failed to create event manager");
    }

    _context->Jobs = CreateUnique<JobSystem>();

    _context->Input = CreateUnique<pal::Input>(_context->Events.get());
    if (!_context->Input)
    {
      throw std::runtime_error("Failed to create input manager");
    }

    auto window = pal::CreateWindow(_context->Settings.WindowSettings);
    if (!window.has_value())
    {
      throw std::runtime_error("Failed to create window: " + window.error());
    }
    _context->Window = krys::move(window.value());

    auto cwd = std::filesystem::current_path();
    _context->VFS =
      io::VirtualFileSystemBuilder().Mount<io::NativeFileBackend>(io::Path("/"), io::Path(cwd)).Build();
    if (!_context->VFS)
    {
      throw std::runtime_error("Failed to create virtual file system");
    }

    auto device = gfx::Device::Create({.EnableValidation = true});
    if (!device.has_value())
    {
      throw std::runtime_error("Failed to create the graphics device: " + device.error());
    }
    _context->Device = krys::move(device.value());

    // The window's size in pixels, which its monitor's DPI scales.
    auto windowSize = _context->Window->GetSize();
    auto swapchain = _context->Device->CreateSwapchain({
      .Window = _context->Window->GetWindowHandle(),
      .Width = windowSize.Width,
      .Height = windowSize.Height,
      .Format = gfx::TextureFormat::RGBA8Unorm,
      .VSync = _context->Settings.WindowSettings.VSync,
    });
    if (!swapchain.has_value())
    {
      throw std::runtime_error("Failed to create the swapchain: " + swapchain.error());
    }
    _context->Swapchain = swapchain.value();
  }

  pal::WindowCallbacks Application::CreateWindowCallbacks() noexcept
  {
    using namespace pal;

    return {
      .OnMouseMove = [&](WindowHandle window, float deltaX, float deltaY, float clientX, float clientY,
                         KeyModifiers modifiers) noexcept
      { _context->Input->OnMouseMoveEvent(window, deltaX, deltaY, clientX, clientY, modifiers); },

      .OnLockedMouseMove = [&](WindowHandle window, float deltaX, float deltaY, float rawDeltaX,
                               float rawDeltaY, KeyModifiers modifiers) noexcept
      { _context->Input->OnLockedMouseMoveEvent(window, deltaX, deltaY, rawDeltaX, rawDeltaY, modifiers); },

      .OnMouseButton =
        [&](WindowHandle window, MouseButton button, MouseButtonState state, KeyModifiers modifiers) noexcept
      { _context->Input->OnMouseButtonEvent(window, button, state, modifiers); },

      .OnMouseScroll = [&](WindowHandle window, float deltaX, float deltaY, float clientX, float clientY,
                           KeyModifiers modifiers) noexcept
      { _context->Input->OnMouseScrollEvent(window, deltaX, deltaY, clientX, clientY, modifiers); },
      .OnTouchpadPan = [&](WindowHandle window, const TouchpadPanInput &input) noexcept
      { _context->Input->OnTouchpadPanEvent(window, input); },
      .OnPointer = [&](WindowHandle window, const PointerInput &input) noexcept
      { _context->Input->OnPointerEvent(window, input); },

      .OnKey = [&](WindowHandle window, Key key, KeyState state, KeyModifiers modifiers,
                   const KeyText &text) noexcept
      { _context->Input->OnKeyboardEvent(window, key, state, modifiers, text); },

      .OnText = [&](WindowHandle window, const utf8_string &text) noexcept
      { _context->Input->OnTextEvent(window, text); },

      .OnComposition = [&](WindowHandle window, const CompositionInput &input) noexcept
      { _context->Input->OnCompositionEvent(window, input); },

      .OnClose = [&](WindowHandle window) noexcept
      { _context->Events->Enqueue(CreateUnique<WindowCloseEvent>(window)); },

      .OnResize =
        [&](WindowHandle window, uint32 width, uint32 height) noexcept
      {
        _context->Events->Enqueue(CreateUnique<WindowResizeEvent>(window, width, height));
        _context->Device->ResizeSwapchain(_context->Swapchain, width, height);
      },
      .OnMinimise =
        [&](WindowHandle window) noexcept
      {
        _context->Events->Enqueue(CreateUnique<WindowMinimiseEvent>(window));
        _isWindowMinimised = true;
      },
      .OnRestore =
        [&](WindowHandle window) noexcept
      {
        _context->Events->Enqueue(CreateUnique<WindowRestoreEvent>(window));
        _isWindowMinimised = false;
      },
      .OnDPIChange = [&](WindowHandle window, int dpi) noexcept
      { _context->Events->Enqueue(CreateUnique<WindowDPIChangeEvent>(window, dpi)); },
      .OnFocusChange = [&](WindowHandle window, bool focused) noexcept
      { _context->Events->Enqueue(CreateUnique<WindowFocusEvent>(window, focused)); },
      .OnDrag = [&](WindowHandle window, const DragInput &input) noexcept
      { _context->Input->OnDragEvent(window, input); },
      .OnClipboardChange = [&](WindowHandle window) noexcept
      { _context->Events->Enqueue(CreateUnique<SystemClipboardChangeEvent>(window)); },
    };
  }

  void Application::ClampFramerate(const nanoseconds start, nanoseconds &elapsed)
  {
    const nanoseconds targetFrameTime = nanoseconds(1s) / _context->Settings.RenderFramerate;
    while (elapsed < (targetFrameTime - 2ms))
    {
      pal::Sleep(1ms);
      elapsed = MonotonicTime::Now() - start;
    }

    // Yield the thread to the OS for the remaining time, avoids busy waiting.
    do
    {
      std::this_thread::yield();
      elapsed = MonotonicTime::Now() - start;
    } while (elapsed < targetFrameTime);
  }

#pragma region Lifecycle Methods

  void Application::OnInit() noexcept
  {
  }

  void Application::OnUpdate(seconds) noexcept
  {
  }

  void Application::OnFixedUpdate(seconds) noexcept
  {
  }

  void Application::OnRender(gfx::CommandBuffer &) noexcept
  {
  }

  void Application::OnShutdown() noexcept
  {
  }

#pragma endregion
}
