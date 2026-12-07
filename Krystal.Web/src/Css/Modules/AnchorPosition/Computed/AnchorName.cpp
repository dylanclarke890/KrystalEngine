#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/AnchorNames.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::AnchorNames
    CSSValueConversion<css::computed::AnchorNames>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::AnchorNames>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::None) -> css::computed::AnchorNames { return css::keywords::None {}; },
      [&](const css::CommaSeparatedList<css::CustomIdentifier> &names) -> css::computed::AnchorNames
      {
        return css::computed::AnchorNameList(
          std::from_range,
          names
            | std::views::transform([&](const css::CustomIdentifier &name)
                                    { return ScopedName {name.Value, state.StyleScopeOrdinal()}; }));
      });
  }
}
