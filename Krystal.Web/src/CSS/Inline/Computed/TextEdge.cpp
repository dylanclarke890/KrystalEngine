#include "Krystal.Web/CSS/Inline/Specified/Types/TextEdge.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextEdge.hpp"
#include "Krystal.Web/CSS/Inline/Specified/LineFitEdge.hpp"
#include "Krystal.Web/CSS/Inline/Specified/TextBoxEdge.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD css::computed::TextEdgeOver
      ComputedTextEdgeOver(const specified::TextEdgeOver &over) noexcept
    {
      return krys::SwitchOn(
        over, [](keywords::Text) { return css::computed::TextEdgeOver::Text; },
        [](keywords::Cap) { return css::computed::TextEdgeOver::Cap; },
        [](keywords::Ex) { return css::computed::TextEdgeOver::Ex; },
        [](keywords::Ideographic) { return css::computed::TextEdgeOver::Ideographic; },
        [](keywords::IdeographicInk) { return css::computed::TextEdgeOver::IdeographicInk; });
    }

    KRYS_NODISCARD css::computed::TextEdgeUnder
      ComputedTextEdgeUnder(const specified::TextEdgeUnder &under) noexcept
    {
      return krys::SwitchOn(
        under, [](keywords::Text) { return css::computed::TextEdgeUnder::Text; },
        [](keywords::Alphabetic) { return css::computed::TextEdgeUnder::Alphabetic; },
        [](keywords::Ideographic) { return css::computed::TextEdgeUnder::Ideographic; },
        [](keywords::IdeographicInk) { return css::computed::TextEdgeUnder::IdeographicInk; });
    }

    /// @brief The edges @p edge names, its under edge filled in when it's left out.
    KRYS_NODISCARD computed::TextEdgePair ComputedTextEdge(const specified::TextEdge &edge) noexcept
    {
      auto over = ComputedTextEdgeOver(edge.Over());
      if (edge.Under())
      {
        return {over, ComputedTextEdgeUnder(*edge.Under())};
      }
      switch (over)
      {
        case css::computed::TextEdgeOver::Ideographic:
          return {over, css::computed::TextEdgeUnder::Ideographic};
        case css::computed::TextEdgeOver::IdeographicInk:
          return {over, css::computed::TextEdgeUnder::IdeographicInk};
        default: return {over, css::computed::TextEdgeUnder::Text};
      }
    }

    template <typename Computed, typename Specified>
    KRYS_NODISCARD Computed ConvertTextEdge(const Specified &value) noexcept
    {
      using Keyword = typename Computed::Keyword;
      return krys::SwitchOn(
        value, [](Keyword) -> Computed { return Keyword {}; },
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
