#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/AnchorPosition/Computed/AnchorNames.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/AnchorNames.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::traits
{
  computed::AnchorNames
    ToComputed<computed::AnchorNames>::operator()(const specified::AnchorNames &value,
                                                  const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::None) -> computed::AnchorNames { return keywords::None {}; },
      [&](const CommaSeparated<SmallList<CustomIdentifier, 0>> &names) -> computed::AnchorNames
      {
        return computed::AnchorNameList(
          std::from_range,
          names
            | std::views::transform(
              [&](const CustomIdentifier &name)
              { return css::computed::ScopedName {name.Value, state.StyleScopeOrdinal()}; }));
      });
  }
}
