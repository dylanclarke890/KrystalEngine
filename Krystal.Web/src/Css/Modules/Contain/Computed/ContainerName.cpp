#include "Krystal.Web/Css/Modules/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Contain/Specified/ContainerNames.hpp"
#include <ranges>

namespace krys::web::style
{
  css::computed::ContainerNames SpecifiedConversion<css::computed::ContainerNames>::operator()(
    BuilderState &state, const css::specified::ContainerNames &value) noexcept
  {
    return krys::SwitchOn(
      value.Value,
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
