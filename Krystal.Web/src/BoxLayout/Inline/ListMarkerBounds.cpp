#include "Krystal.Web/BoxLayout/Inline/ListMarkerBounds.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"

#include <algorithm>
#include <cmath>

namespace krys::web::layout
{
  KRYS_NODISCARD bool IsBulletMarker(const css::ComputedStyle &style) noexcept
  {
    const auto &listStyleType = style.ListStyleType();
    return listStyleType.IsDisc() || listStyleType.IsCircle() || listStyleType.IsSquare();
  }

  KRYS_NODISCARD Pair<float, float> ListMarkerLayoutBounds(const css::ComputedStyle &style,
                                                           utf8_stringview text) noexcept
  {
    auto ascentAndDescent = [](const FontMetrics &metrics, float lineHeight)
    {
      auto ascent = std::round(metrics.Ascent);
      auto descent = std::round(metrics.Descent);
      auto halfLeading = (lineHeight - (ascent + descent)) / 2.f;
      return Pair<float, float> {std::floor(ascent + halfLeading), std::ceil(descent + halfLeading)};
    };
    const auto &primaryMetrics = style.MetricsOfPrimaryFont();
    if (!style.LineHeight().IsNormal())
    {
      return ascentAndDescent(primaryMetrics, std::floor(style.ComputedLineHeight()));
    }
    auto bounds = ascentAndDescent(primaryMetrics, std::round(primaryMetrics.LineSpacing));
    auto primaryHeight = std::round(primaryMetrics.Height());
    HashSet<RefPtr<const Font>> fallbackFonts;
    (void)style.GetFontCascade().Width(
      TextRun {.Text = text, .Direction = style.GetWritingMode().BidiDirection()}, &fallbackFonts);
    for (const auto &font : fallbackFonts)
    {
      const auto &metrics = font->Metrics();
      if (primaryHeight >= std::floor(metrics.Height()))
      {
        continue;
      }
      auto fallbackBounds = ascentAndDescent(metrics, std::round(metrics.LineSpacing));
      bounds.first = std::max(bounds.first, fallbackBounds.first);
      bounds.second = std::max(bounds.second, fallbackBounds.second);
    }
    return bounds;
  }
}
