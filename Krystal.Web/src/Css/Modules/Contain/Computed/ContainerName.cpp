#include "Krystal.Web/Css/Modules/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Contain/Specified/ContainerNames.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include <ranges>

namespace krys::web::style
{
  css::computed::ContainerNames
    CSSValueConversion<css::computed::ContainerNames>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::ContainerNames>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::None) -> css::computed::ContainerNames { return css::keywords::None {}; },
      [&](const css::SpaceSeparatedList<css::CustomIdentifier> &names) -> css::computed::ContainerNames
      {
        return css::computed::ContainerNameList(
          std::from_range,
          names
            | std::views::transform([&](const css::CustomIdentifier &name)
                                    { return ScopedName {name.Value, state.StyleScopeOrdinal()}; }));
      });
  }
}
