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

    KRYS_NODISCARD css::specified::TextEdgeOver SpecifiedTextEdgeOver(TextEdgeOver over) noexcept
    {
      switch (over)
      {
        case TextEdgeOver::Text:           return css::keywords::Text {};
        case TextEdgeOver::Cap:            return css::keywords::Cap {};
        case TextEdgeOver::Ex:             return css::keywords::Ex {};
        case TextEdgeOver::Ideographic:    return css::keywords::Ideographic {};
        case TextEdgeOver::IdeographicInk: return css::keywords::IdeographicInk {};
      }
      std::unreachable();
    }

    KRYS_NODISCARD css::specified::TextEdgeUnder SpecifiedTextEdgeUnder(TextEdgeUnder under) noexcept
    {
      switch (under)
      {
        case TextEdgeUnder::Text:           return css::keywords::Text {};
        case TextEdgeUnder::Alphabetic:     return css::keywords::Alphabetic {};
        case TextEdgeUnder::Ideographic:    return css::keywords::Ideographic {};
        case TextEdgeUnder::IdeographicInk: return css::keywords::IdeographicInk {};
      }
      std::unreachable();
    }

    /// @brief @p edge, leaving out the under edge when its over edge implies it.
    KRYS_NODISCARD css::specified::TextEdge
      SpecifiedTextEdge(const css::computed::TextEdgePair &edge) noexcept
    {
      css::specified::TextEdge result {.Over = SpecifiedTextEdgeOver(edge.Over)};
      if (ComputedTextEdge(result).Under != edge.Under)
      {
        result.Under = SpecifiedTextEdgeUnder(edge.Under);
      }
      return result;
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

    template <typename Specified, typename Computed>
    KRYS_NODISCARD Ref<css::Value> CreateTextEdge(const Computed &value) noexcept
    {
      using Keyword = typename Computed::Keyword;
      if (auto pair = value.TryTextEdgePair())
      {
        return css::TypedValue<Specified>::Create(Specified {SpecifiedTextEdge(*pair)});
      }
      return css::TypedValue<Specified>::Create(Specified {Keyword {}});
    }
  }

  css::computed::TextBoxEdge
    CSSValueConversion<css::computed::TextBoxEdge>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    return ConvertTextEdge<css::computed::TextBoxEdge, css::specified::TextBoxEdge>(state, value);
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::TextBoxEdge>::operator()(css::ValuePool &, const RenderStyle &,
                                                             const css::computed::TextBoxEdge &value) noexcept
  {
    return CreateTextEdge<css::specified::TextBoxEdge>(value);
  }

  css::computed::LineFitEdge
    CSSValueConversion<css::computed::LineFitEdge>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    return ConvertTextEdge<css::computed::LineFitEdge, css::specified::LineFitEdge>(state, value);
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::LineFitEdge>::operator()(css::ValuePool &, const RenderStyle &,
                                                             const css::computed::LineFitEdge &value) noexcept
  {
    return CreateTextEdge<css::specified::LineFitEdge>(value);
  }
}
