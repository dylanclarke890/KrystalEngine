#include "Krystal.Web/Css/Contain/Computed/ContainerName.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Contain/Specified/ContainerName.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include <ranges>

namespace krys::web::css::traits
{
  computed::ContainerName
    ToComputed<computed::ContainerName>::operator()(const specified::ContainerName &value,
                                                    const StyleBuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::None) -> computed::ContainerName { return keywords::None {}; },
      [&](const SpaceSeparated<SmallList<CustomIdentifier, 0>> &names) -> computed::ContainerName
      {
        return computed::ContainerNameList(
          std::from_range, names
                             | std::views::transform(
                               [&](const CustomIdentifier &name)
                               { return computed::ScopedName {name.Value, state.StyleScopeOrdinal()}; }));
      });
  }
}
