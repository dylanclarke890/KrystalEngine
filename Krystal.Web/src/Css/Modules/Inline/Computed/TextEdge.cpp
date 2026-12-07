#include "Krystal.Web/Css/Modules/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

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
    KRYS_NODISCARD Computed ConvertTextEdge(BuilderState &state, const css::Value &value) noexcept
    {
      using Keyword = typename Computed::Keyword;
      const auto *edge = RequiredDowncast<css::TypedValue<Specified>>(state, value);
      if (!edge)
      {
        return Keyword {};
      }
      return krys::SwitchOn(
        edge->Get().Value, [](Keyword) -> Computed { return Keyword {}; },
        [](const css::specified::TextEdge &specified) -> Computed
        {
          auto pair = ComputedTextEdge(specified);
          return {pair.Over, pair.Under};
        });
    }
  }

  css::computed::TextBoxEdge
    CSSValueConversion<css::computed::TextBoxEdge>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    return ConvertTextEdge<css::computed::TextBoxEdge, css::specified::TextBoxEdge>(state, value);
  }

  css::computed::LineFitEdge
    CSSValueConversion<css::computed::LineFitEdge>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    return ConvertTextEdge<css::computed::LineFitEdge, css::specified::LineFitEdge>(state, value);
  }
}
