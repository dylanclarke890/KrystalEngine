#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitChars.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Text/Specified/HyphenateLimitChars.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::traits
{
  computed::HyphenateLimitChars
    ToComputed<computed::HyphenateLimitChars>::operator()(const specified::HyphenateLimitChars &value,
                                                          const ComputationContext &context) noexcept
  {
    using Edge = computed::HyphenateLimitEdge;
    auto convert = [&](const specified::HyphenateLimitEdge &edge)
    {
      return krys::SwitchOn(
        edge, [](keywords::Auto keyword) -> Edge { return keyword; },
        [&](const auto &integer) -> Edge { return css::ToComputed<Edge::Value>(integer, context); });
    };
    return krys::SwitchOn(
      value, [&](const specified::HyphenateLimitEdge &word) -> computed::HyphenateLimitChars
      { return {convert(word), keywords::Auto {}, keywords::Auto {}}; },
      [&](const auto &limits) -> computed::HyphenateLimitChars
      {
        // A missing third value is the same as the second.
        auto before = convert(GetPart<1>(limits));
        if constexpr (PartCount<remove_cvref_t<decltype(limits)>> == 3uz)
        {
          return {convert(GetPart<0>(limits)), before, convert(GetPart<2>(limits))};
        }
        else
        {
          return {convert(GetPart<0>(limits)), before, before};
        }
      });
  }
}
