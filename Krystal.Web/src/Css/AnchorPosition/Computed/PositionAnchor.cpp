#include "Krystal.Web/Css/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"

namespace krys::web::css
{
  computed::PositionAnchor
    traits::ToComputed<computed::PositionAnchor>::operator()(const specified::PositionAnchor &value,
                                                             const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::Auto) -> computed::PositionAnchor { return keywords::Auto {}; },
      [&](const CustomIdentifier &name) -> computed::PositionAnchor
      { return css::computed::ScopedName {name.Value, state.StyleScopeOrdinal()}; });
  }
}
