#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedFlags.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  InheritedFlags::InheritedFlags() noexcept
      : PointerEvents(ToUnderlying(css::computed::InitialPointerEvents())),
        Visibility(ToUnderlying(css::computed::InitialVisibility())), HasExplicitlySetColor(false),
        CursorType(ToUnderlying(css::computed::InitialCursor().Predefined))
  {
  }
}
