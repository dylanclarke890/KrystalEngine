#include "Krystal.Web/Css/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/Css/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/Css/Inline/Specified/LineFitEdge.hpp"
#include "Krystal.Web/Css/Inline/Specified/TextBoxEdge.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD TextEdgeOver ComputedTextEdgeOver(const specified::TextEdgeOver &over) noexcept
    {
      return krys::SwitchOn(
        over, [](keywords::Text) { return TextEdgeOver::Text; },
        [](keywords::Cap) { return TextEdgeOver::Cap; }, [](keywords::Ex) { return TextEdgeOver::Ex; },
        [](keywords::Ideographic) { return TextEdgeOver::Ideographic; },
        [](keywords::IdeographicInk) { return TextEdgeOver::IdeographicInk; });
    }

    KRYS_NODISCARD TextEdgeUnder ComputedTextEdgeUnder(const specified::TextEdgeUnder &under) noexcept
    {
      return krys::SwitchOn(
        under, [](keywords::Text) { return TextEdgeUnder::Text; },
        [](keywords::Alphabetic) { return TextEdgeUnder::Alphabetic; },
        [](keywords::Ideographic) { return TextEdgeUnder::Ideographic; },
        [](keywords::IdeographicInk) { return TextEdgeUnder::IdeographicInk; });
    }

    /// @brief The edges @p edge names, its under edge filled in when it's left out.
    KRYS_NODISCARD computed::TextEdgePair ComputedTextEdge(const specified::TextEdge &edge) noexcept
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
        [](const specified::TextEdge &specified) -> Computed
        {
          auto pair = ComputedTextEdge(specified);
          return {pair.Over, pair.Under};
        });
    }
  }
}

namespace krys::web::css::traits
{
  computed::TextBoxEdge
    ToComputed<computed::TextBoxEdge>::operator()(const specified::TextBoxEdge &value) noexcept
  {
    return ConvertTextEdge<computed::TextBoxEdge>(value);
  }

  computed::LineFitEdge
    ToComputed<computed::LineFitEdge>::operator()(const specified::LineFitEdge &value) noexcept
  {
    return ConvertTextEdge<computed::LineFitEdge>(value);
  }
}
