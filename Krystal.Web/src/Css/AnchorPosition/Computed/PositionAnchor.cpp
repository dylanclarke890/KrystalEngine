#include "Krystal.Web/Css/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"

namespace krys::web::style
{
  css::computed::PositionAnchor SpecifiedConversion<css::computed::PositionAnchor>::operator()(
    BuilderState &state, const css::specified::PositionAnchor &value) noexcept
  {
    return krys::SwitchOn(
      value.Value,
      [](css::keywords::Auto) -> css::computed::PositionAnchor { return css::keywords::Auto {}; },
      [&](const css::CustomIdentifier &name) -> css::computed::PositionAnchor
      { return ScopedName {name.Value, state.StyleScopeOrdinal()}; });
  }
}
