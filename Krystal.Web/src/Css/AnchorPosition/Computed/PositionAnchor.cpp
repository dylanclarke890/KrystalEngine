#include "Krystal.Web/Css/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"

namespace krys::web::css::traits
{
  computed::PositionAnchor
    ToComputed<computed::PositionAnchor>::operator()(const specified::PositionAnchor &value,
                                                     const StyleBuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::Auto) -> computed::PositionAnchor { return keywords::Auto {}; },
      [&](const CustomIdentifier &name) -> computed::PositionAnchor
      { return computed::ScopedName {name.Value, state.StyleScopeOrdinal()}; });
  }
}
