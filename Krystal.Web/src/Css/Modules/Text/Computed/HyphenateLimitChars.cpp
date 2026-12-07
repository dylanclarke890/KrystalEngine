#include "Krystal.Web/Css/Modules/Text/Computed/HyphenateLimitChars.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::HyphenateLimitChars SpecifiedConversion<css::computed::HyphenateLimitChars>::operator()(
    BuilderState &state, const css::specified::HyphenateLimitChars &value) noexcept
  {
    using Edge = css::computed::HyphenateLimitEdge;
    auto convert = [&](const css::specified::HyphenateLimitEdge &edge)
    {
      return krys::SwitchOn(
        edge, [](css::keywords::Auto keyword) -> Edge { return keyword; }, [&](const auto &integer) -> Edge
        { return ConvertToStyle(css::specified::Integer<css::NonNegative, short> {integer}, state); });
    };
    return krys::SwitchOn(
      value, [&](const css::specified::HyphenateLimitEdge &word) -> css::computed::HyphenateLimitChars
      { return {convert(word), css::keywords::Auto {}, css::keywords::Auto {}}; },
      [&](const auto &limits) -> css::computed::HyphenateLimitChars
      {
        // A missing third value is the same as the second.
        auto before = convert(get<1>(limits));
        if constexpr (std::tuple_size_v<remove_cvref_t<decltype(limits)>> == 3uz)
        {
          return {convert(get<0>(limits)), before, convert(get<2>(limits))};
        }
        else
        {
          return {convert(get<0>(limits)), before, before};
        }
      });
  }
}
