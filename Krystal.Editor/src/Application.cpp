#include "Krystal.Editor/Application.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/IO/Backends/NativeFileBackend.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/Utils/ScopedProfiler.hpp"
#include "Krystal.Maths/Random.hpp"
#include "Krystal.PAL/Input/Input.hpp"
#include "Krystal.PAL/Platform.hpp"
#include <thread>
#include <utility>

namespace krys
{
  /// @brief Keeps the application's input state, swapchain and minimised state up to date with its window,
  /// then passes each event on to the application.
  class Application::WindowEvents final : public pal::WindowListener
  {
  private:
    Application &_application;

  public:
    explicit WindowEvents(Application &application) noexcept : _application(application)
    {
    }

    void OnMouseMove(pal::WindowHandle window, float deltaX, float deltaY, float clientX, float clientY,
                     pal::KeyModifiers modifiers) noexcept override
    {
      Input().TrackMouseMove(deltaX, deltaY, clientX, clientY);
      _application.OnMouseMove(window, deltaX, deltaY, clientX, clientY, modifiers);
    }

    void OnLockedMouseMove(pal::WindowHandle window, float deltaX, float deltaY, float rawDeltaX,
                           float rawDeltaY, pal::KeyModifiers modifiers) noexcept override
    {
      Input().TrackLockedMouseMove(rawDeltaX, rawDeltaY);
      _application.OnLockedMouseMove(window, deltaX, deltaY, rawDeltaX, rawDeltaY, modifiers);
    }

    void OnMouseButton(pal::WindowHandle window, pal::MouseButton button, pal::MouseButtonState state,
                       pal::KeyModifiers modifiers) noexcept override
    {
      Input().TrackMouseButton(button, state);
      _application.OnMouseButton(window, button, state, modifiers);
    }

    void OnMouseScroll(pal::WindowHandle window, float deltaX, float deltaY, float clientX, float clientY,
                       pal::KeyModifiers modifiers) noexcept override
    {
      Input().TrackMouseScroll(deltaX, deltaY, clientX, clientY);
      _application.OnMouseScroll(window, deltaX, deltaY, clientX, clientY, modifiers);
    }

    void OnTouchpadPan(pal::WindowHandle window, const pal::TouchpadPanInput &input) noexcept override
    {
      Input().TrackCursor(input.ClientX, input.ClientY);
      _application.OnTouchpadPan(window, input);
    }

    void OnPointer(pal::WindowHandle window, const pal::PointerInput &input) noexcept override
    {
      _application.OnPointer(window, input);
    }

    void OnKey(pal::WindowHandle window, pal::Key key, pal::KeyState state, pal::KeyModifiers modifiers,
               const pal::KeyText &text) noexcept override
    {
      Input().TrackKey(key, state);
      _application.OnKey(window, key, state, modifiers, text);
    }

    void OnText(pal::WindowHandle window, const utf8_string &text) noexcept override
    {
      _application.OnText(window, text);
    }

    void OnComposition(pal::WindowHandle window, const pal::CompositionInput &input) noexcept override
    {
      _application.OnComposition(window, input);
    }

    void OnClose(pal::WindowHandle window) noexcept override
    {
      _application.OnClose(window);
    }

    void OnResize(pal::WindowHandle window, uint32 width, uint32 height) noexcept override
    {
      _application._context->Device->ResizeSwapchain(_application._context->Swapchain, width, height);
      _application.OnResize(window, width, height);
    }

    void OnMinimise(pal::WindowHandle window) noexcept override
    {
      _application._isWindowMinimised = true;
      _application.OnMinimise(window);
    }

    void OnRestore(pal::WindowHandle window) noexcept override
    {
      _application._isWindowMinimised = false;
      _application.OnRestore(window);
    }

    void OnDPIChange(pal::WindowHandle window, uint32 dpi) noexcept override
    {
      _application.OnDPIChange(window, dpi);
    }

    void OnFocusChange(pal::WindowHandle window, bool focused) noexcept override
    {
      _application.OnFocusChange(window, focused);
    }

    void OnDisplayChange(pal::WindowHandle window) noexcept override
    {
      _application.OnDisplayChange(window);
    }

    void OnDrag(pal::WindowHandle window, const pal::DragInput &input) noexcept override
    {
      _application.OnDrag(window, input);
    }

    void OnClipboardChange(pal::WindowHandle window) noexcept override
    {
      _application.OnClipboardChange(window);
    }

  private:
    KRYS_NODISCARD pal::Input &Input() const noexcept
    {
      return *_application._context->Input;
    }
  };

  Application::Application(int argc, char **argv, const ApplicationSettings &settings)
      : _context(CreateUnique<ApplicationContext>())
  {
    pal::Initialise();
    Random::Initialise();

    CreateServices(argc, argv, settings);

    _windowEvents = CreateUnique<WindowEvents>(*this);
    _context->Window->SetListener(_windowEvents.get(), settings.WindowInputs);
  }

  Application::~Application() noexcept
  {
    // The jobs go first: what they post back to must still be there.
    _context->Jobs.reset();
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

    _context->Jobs = CreateUnique<JobSystem>();

    _context->Input = CreateUnique<pal::Input>(this);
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
