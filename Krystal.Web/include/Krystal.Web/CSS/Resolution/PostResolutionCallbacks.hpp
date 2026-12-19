#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Types/Func.hpp"

namespace krys::web
{
  class Document;
}

namespace krys::web::css
{
  /// @brief Runs @p callback once style resolution and the render tree update are over: when the outermost
  /// PostResolutionCallbackDisabler goes away. Work that can lay out, or change what's being styled, waits
  /// for that.
  /// @note Deprecated: a process-wide queue drained by the outermost disabler, outside the event loop. Its
  /// one user (form controls updating their renderers) should move to a step at the end of the document's
  /// style update.
  void DeprecatedQueuePostResolutionCallback(Func<void()> &&callback) noexcept;

  /// @brief Whether a PostResolutionCallbackDisabler is alive, so queued callbacks wait.
  KRYS_NODISCARD bool PostResolutionCallbacksAreSuspended() noexcept;

  /// @brief Holds the callbacks queued with DeprecatedQueuePostResolutionCallback while it's alive; the
  /// outermost runs them when it goes away, unless told not to.
  class PostResolutionCallbackDisabler
  {
    KRYS_NON_COPY_MOVABLE(PostResolutionCallbackDisabler);

  public:
    enum class DrainCallbacks : bool
    {
      No,
      Yes,
    };

  private:
    DrainCallbacks _drainCallbacks;

  public:
    explicit PostResolutionCallbackDisabler(Document &document,
                                            DrainCallbacks drainCallbacks = DrainCallbacks::Yes) noexcept;

    ~PostResolutionCallbackDisabler() noexcept;
  };
}
