#include "Krystal.Web/Css/Text/Computed/HyphenateLimitChars.hpp"

#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Text/Specified/HyphenateLimitChars.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeywordConversion.hpp"

namespace krys::web::css::traits
{
  computed::HyphenateLimitChars
    ToComputed<computed::HyphenateLimitChars>::operator()(const specified::HyphenateLimitChars &value,
                                                          const StyleBuilderState &state) noexcept
  {
    using Edge = computed::HyphenateLimitEdge;
    auto convert = [&](const specified::HyphenateLimitEdge &edge)
    {
      return krys::SwitchOn(
        edge, [](keywords::Auto keyword) -> Edge { return keyword; },
        [&](const auto &integer) -> Edge { return css::ToComputed<Edge::Value>(integer, state); });
    };
    return krys::SwitchOn(
      value, [&](const specified::HyphenateLimitEdge &word) -> computed::HyphenateLimitChars
      { return {convert(word), keywords::Auto {}, keywords::Auto {}}; },
      [&](const auto &limits) -> computed::HyphenateLimitChars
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
