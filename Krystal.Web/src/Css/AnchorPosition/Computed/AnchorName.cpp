#include "Krystal.Web/Css/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/AnchorNames.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"

namespace krys::web::css
{
  computed::AnchorNames
    traits::ToComputed<computed::AnchorNames>::operator()(const specified::AnchorNames &value,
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
