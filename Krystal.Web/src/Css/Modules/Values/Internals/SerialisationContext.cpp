#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"

namespace krys::web::css
{
  const SerialisationContext &DefaultSerialisationContext() noexcept
  {
    constexpr static SerialisationContext context;
    return context;
  }
}
