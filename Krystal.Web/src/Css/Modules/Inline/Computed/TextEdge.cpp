#include "Krystal.Web/Css/Modules/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/TextBoxEdge.hpp"

namespace krys::web::style
{
  namespace
  {
    KRYS_NODISCARD TextEdgeOver ComputedTextEdgeOver(const css::specified::TextEdgeOver &over) noexcept
    {
      return krys::SwitchOn(
        over, [](css::keywords::Text) { return TextEdgeOver::Text; }, [](css::keywords::Cap)
        { return TextEdgeOver::Cap; }, [](css::keywords::Ex) { return TextEdgeOver::Ex; },
        [](css::keywords::Ideographic) { return TextEdgeOver::Ideographic; },
        [](css::keywords::IdeographicInk) { return TextEdgeOver::IdeographicInk; });
    }

    KRYS_NODISCARD TextEdgeUnder ComputedTextEdgeUnder(const css::specified::TextEdgeUnder &under) noexcept
    {
      return krys::SwitchOn(
        under, [](css::keywords::Text) { return TextEdgeUnder::Text; },
        [](css::keywords::Alphabetic) { return TextEdgeUnder::Alphabetic; },
        [](css::keywords::Ideographic) { return TextEdgeUnder::Ideographic; },
        [](css::keywords::IdeographicInk) { return TextEdgeUnder::IdeographicInk; });
    }

    /// @brief The edges @p edge names, its under edge filled in when it's left out.
    KRYS_NODISCARD css::computed::TextEdgePair ComputedTextEdge(const css::specified::TextEdge &edge) noexcept
    {
      auto over = ComputedTextEdgeOver(edge.Over);
      if (edge.Under)
      {
        return {over, ComputedTextEdgeUnder(*edge.Under)};
      }
      switch (over)
      {
        case TextEdgeOver::Ideographic:    return {over, TextEdgeUnder::Ideographic};
        case TextEdgeOver::IdeographicInk: return {over, TextEdgeUnder::IdeographicInk};
        default:                           return {over, TextEdgeUnder::Text};
      }
    }

    template <typename Computed, typename Specified>
    KRYS_NODISCARD Computed ConvertTextEdge(const Specified &value) noexcept
    {
      using Keyword = typename Computed::Keyword;
      return krys::SwitchOn(
        value.Value, [](Keyword) -> Computed { return Keyword {}; },
        [](const css::specified::TextEdge &specified) -> Computed
        {
          auto pair = ComputedTextEdge(specified);
          return {pair.Over, pair.Under};
        });
    }
  }

  css::computed::TextBoxEdge SpecifiedConversion<css::computed::TextBoxEdge>::operator()(
    BuilderState &, const css::specified::TextBoxEdge &value) noexcept
  {
    return ConvertTextEdge<css::computed::TextBoxEdge>(value);
  }

  css::computed::LineFitEdge SpecifiedConversion<css::computed::LineFitEdge>::operator()(
    BuilderState &, const css::specified::LineFitEdge &value) noexcept
  {
    return ConvertTextEdge<css::computed::LineFitEdge>(value);
  }
}
