#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::PositionAnchor
    CSSValueConversion<css::computed::PositionAnchor>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::PositionAnchor>>(state, value);
    if (!typed)
    {
      return css::keywords::Auto {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::Auto) -> css::computed::PositionAnchor { return css::keywords::Auto {}; },
      [&](const css::CustomIdentifier &name) -> css::computed::PositionAnchor
      { return ScopedName {name.Value, state.StyleScopeOrdinal()}; });
  }
}
