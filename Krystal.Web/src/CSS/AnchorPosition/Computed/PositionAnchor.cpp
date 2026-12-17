#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"

namespace krys::web::css::traits
{
  computed::PositionAnchor
    ToComputed<computed::PositionAnchor>::operator()(const specified::PositionAnchor &value,
                                                     const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::Auto) -> computed::PositionAnchor { return keywords::Auto {}; },
      [&](const CustomIdentifier &name) -> computed::PositionAnchor
      { return computed::ScopedName {name.Value, context.StyleScopeOrdinal()}; });
  }
}
