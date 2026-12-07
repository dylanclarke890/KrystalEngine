#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/AnchorNames.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"

namespace krys::web::style
{
  css::computed::AnchorNames SpecifiedConversion<css::computed::AnchorNames>::operator()(
    BuilderState &state, const css::specified::AnchorNames &value) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](css::keywords::None) -> css::computed::AnchorNames { return css::keywords::None {}; },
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
