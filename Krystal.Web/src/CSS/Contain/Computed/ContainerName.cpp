#include "Krystal.Web/CSS/Contain/Computed/ContainerName.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Contain/Specified/ContainerName.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include <ranges>

namespace krys::web::css::traits
{
  computed::ContainerName
    ToComputed<computed::ContainerName>::operator()(const specified::ContainerName &value,
                                                    const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::None) -> computed::ContainerName { return keywords::None {}; },
      [&](const auto &names) -> computed::ContainerName
      {
        return computed::ContainerNameList(
          std::from_range, names
                             | std::views::transform(
                               [&](const specified::SingleContainerName &name)
                               { return computed::ScopedName {name.Value, context.StyleScopeOrdinal()}; }));
      });
  }
}
