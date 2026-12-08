#include "Krystal.Web/Css/Contain/Computed/ContainerName.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Contain/Specified/ContainerNames.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include <ranges>

namespace krys::web::css
{
  computed::ContainerNames
    traits::ToComputed<computed::ContainerNames>::operator()(const specified::ContainerNames &value,
                                                             const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::None) -> computed::ContainerNames { return keywords::None {}; },
      [&](const SpaceSeparated<SmallList<CustomIdentifier, 0>> &names) -> computed::ContainerNames
      {
        return computed::ContainerNameList(
          std::from_range,
          names
            | std::views::transform(
              [&](const CustomIdentifier &name)
              { return css::computed::ScopedName {name.Value, state.StyleScopeOrdinal()}; }));
      });
  }
}
