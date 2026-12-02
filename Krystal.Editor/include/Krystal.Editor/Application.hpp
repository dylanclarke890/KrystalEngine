#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/IO/VirtualFileSystem.hpp"
#include "Krystal.Core/Log/ILogger.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Threading/JobSystem.hpp"
#include "Krystal.Core/Time/Duration.hpp"
#include "Krystal.Core/Types/Expected.hpp"
#include "Krystal.Gfx/Device.hpp"
#include "Krystal.PAL/Input/Input.hpp"
#include "Krystal.PAL/IWindow.hpp"
#include "Krystal.PAL/Platform.hpp"
#include <algorithm>
#include <exception>
#include <utility>

namespace krys
{
  class Application;

  /// @brief Create a new `Application`.
  /// @tparam TApplication The derived `Application` type.
  /// @param argc Command line argument count.
  /// @param argv Command line arguments.
  /// @param settings Application settings.
  template <DerivedFrom<Application> TApplication, typename... Args>
  static Expected<UniquePtr<TApplication>> CreateApplication(int argc, char **argv,
                                                             const struct ApplicationSettings &settings,
                                                             Args &&...args) noexcept
  {
    try
    {
      return CreateUnique<TApplication>(argc, argv, settings, std::forward<Args>(args)...);
    }
    catch (const std::exception &e)
    {
      return Unexpected<string>("Exception during application creation: " + string(e.what()));
    }
  }

  struct ApplicationSettings
  {
    string Name;

    log::LoggerSettings GlobalLoggerSettings {};

    pal::WindowSettings WindowSettings {};

    /// @brief The window's optional inputs the application handles.
    pal::WindowInputFlags WindowInputs {};

    uint32 RenderFramerate {60};

    uint32 PhysicsFramerate {30};

    /// @brief Maximum number of physics updates to process per frame if the accumulated time exceeds the
    /// fixed time step. Keep this low to avoid stuttering.
    uint32 MaxPhysicsUpdatesPerFrame {5};
  };

  struct ApplicationContext
  {
    List<string> CommandLineArgs;
    ApplicationSettings Settings {};
    UniquePtr<log::ILogger> Logger;
    /// @brief The worker threads that run the application's jobs, including those that block on files.
    UniquePtr<JobSystem> Jobs;
    UniquePtr<pal::IWindow> Window;
    UniquePtr<pal::Input> Input;
    UniquePtr<io::VirtualFileSystem> VFS;
    UniquePtr<gfx::Device> Device;
    gfx::SwapchainHandle Swapchain {};
  };

  /// @brief Base class for a Krystal application. It hears what happens to its window and gamepads as it
  /// happens (after keeping its input state, swapchain and minimised state up to date), through the
  /// listeners' methods it overrides.
  class Application : public pal::WindowListener, public pal::GamepadListener
  {
    KRYS_NON_COPY_MOVABLE(Application);

    class WindowEvents;

  protected:
    bool _running {false};
    bool _isWindowMinimised {false};
    UniquePtr<ApplicationContext> _context;

  private:
    /// @brief Hears the window first, then passes each event on to the application.
    UniquePtr<WindowEvents> _windowEvents;

  public:
    /// @brief Constructs an `Application`.
    Application(int argc, char **argv, const ApplicationSettings &settings);

    virtual ~Application() noexcept;

    /// @brief Runs the application. Will not return until the app stops running.
    void Run() noexcept;

    /// @brief Stops the application then shuts down all services.
    void Stop() noexcept;

    /// @brief Called once before the application starts running, after all services have been initialized.
    virtual void OnInit() noexcept;

    /// @brief Per-frame update method.
    /// @param dt Delta time since the last frame, in seconds.
    virtual void OnUpdate(seconds dt) noexcept;

    /// @brief Fixed rate update method.
    /// @param dt The fixed time step, in seconds. Does not change unless explicitly set.
    virtual void OnFixedUpdate(seconds dt) noexcept;

    /// @brief Per-frame render method: records the frame into the device's command buffer.
    virtual void OnRender(gfx::CommandBuffer &commands) noexcept;

    /// @brief Called once after the application stops running, before all services are shut down.
    virtual void OnShutdown() noexcept;

  private:
    void CreateServices(int argc, char **argv, const ApplicationSettings &settings);

    /// @brief CPU friendly way to cap the frame rate.
    void ClampFramerate(const nanoseconds start, nanoseconds &elapsed);
  };
}
