#include "Krystal.Web/CSS/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/AnchorName.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::traits
{
  computed::AnchorName ToComputed<computed::AnchorName>::operator()(const specified::AnchorName &value,
                                                                    const StyleBuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::None) -> computed::AnchorName { return keywords::None {}; },
      [&](const CommaSeparated<SmallList<DashedIdentifier, 0>> &names) -> computed::AnchorName
      {
        return computed::AnchorName::List(
          std::from_range, names
                             | std::views::transform(
                               [&](const DashedIdentifier &name)
                               { return computed::ScopedName {name.Value, state.StyleScopeOrdinal()}; }));
      });
  }
}
