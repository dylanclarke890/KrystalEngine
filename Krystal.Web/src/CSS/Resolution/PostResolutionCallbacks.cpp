#include "Krystal.Web/CSS/Resolution/PostResolutionCallbacks.hpp"
#include "Krystal.Core/Containers/List.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD List<Func<void()>> &PostResolutionCallbackQueue() noexcept
    {
      static List<Func<void()>> queue;
      return queue;
    }

    /// @brief How many disablers are alive.
    uint32 PostResolutionDisablerDepth = 0;
  }

  void DeprecatedQueuePostResolutionCallback(Func<void()> &&callback) noexcept
  {
    PostResolutionCallbackQueue().push_back(krys::move(callback));
  }

  bool PostResolutionCallbacksAreSuspended() noexcept
  {
    return PostResolutionDisablerDepth;
  }

  PostResolutionCallbackDisabler::PostResolutionCallbackDisabler(Document &,
                                                                 DrainCallbacks drainCallbacks) noexcept
      : _drainCallbacks(drainCallbacks)
  {
    ++PostResolutionDisablerDepth;
  }

  PostResolutionCallbackDisabler::~PostResolutionCallbackDisabler() noexcept
  {
    if (PostResolutionDisablerDepth == 1 && _drainCallbacks == DrainCallbacks::Yes)
    {
      // A callback can queue more, which run in the same drain: the size is read each time round.
      auto &queue = PostResolutionCallbackQueue();
      for (size_t i = 0; i < queue.size(); ++i)
      {
        auto callback = krys::move(queue[i]);
        callback();
      }
      queue.clear();
    }
    --PostResolutionDisablerDepth;
  }
}
