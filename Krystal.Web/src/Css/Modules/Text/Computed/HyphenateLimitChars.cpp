#include "Krystal.Web/Css/Modules/Text/Computed/HyphenateLimitChars.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::HyphenateLimitChars
    CSSValueConversion<css::computed::HyphenateLimitChars>::operator()(BuilderState &state,
                                                                       const css::Value &value) noexcept
  {
    if (const auto *typed = DynamicDowncast<css::TypedValue<css::specified::HyphenateLimitChars>>(value))
    {
      using Edge = css::computed::HyphenateLimitEdge;
      auto convert = [&](const css::specified::HyphenateLimitEdge &edge)
      {
        return krys::SwitchOn(
          edge, [](css::keywords::Auto keyword) -> Edge { return keyword; }, [&](const auto &integer) -> Edge
          { return ConvertToStyle(css::specified::Integer<css::NonNegative, short> {integer}, state); });
      };
      return krys::SwitchOn(
        typed->Get(),
        [&](const css::specified::HyphenateLimitEdge &word) -> css::computed::HyphenateLimitChars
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

    // Computed values are still made as primitive values and lists.
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      auto word = ConvertCSSValueToStyle<css::computed::HyphenateLimitEdge>(state, *primitiveValue);
      return {word, css::keywords::Auto {}, css::keywords::Auto {}};
    }

    auto list = RequiredListDowncast<css::ValueList, css::PrimitiveValue>(state, value);
    if (!list)
    {
      return css::keywords::Auto {};
    }

    // A missing third value is the same as the second.
    auto word = ConvertCSSValueToStyle<css::computed::HyphenateLimitEdge>(state, (*list)[0]);
    auto before = list->size() > 1
                    ? ConvertCSSValueToStyle<css::computed::HyphenateLimitEdge>(state, (*list)[1])
                    : css::computed::HyphenateLimitEdge {css::keywords::Auto {}};
    auto after = list->size() > 2
                   ? ConvertCSSValueToStyle<css::computed::HyphenateLimitEdge>(state, (*list)[2])
                   : before;
    return {word, before, after};
  }
}
