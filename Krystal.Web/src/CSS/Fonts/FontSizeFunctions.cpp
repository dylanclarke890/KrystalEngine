#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace krys::web::css
{
  namespace
  {
    /// @brief How many keywords there are from `xx-small` to `xxx-large`.
    constexpr size_t KeywordCount = 8;

    static_assert(ToUnderlying(KeywordId::XxxLarge) - ToUnderlying(KeywordId::XxSmall) + 1 == KeywordCount);

    /// @brief Each keyword's size, relative to `medium`.
    /// @see https://drafts.csswg.org/css-fonts-4/#absolute-size-mapping
    constexpr Array<float, KeywordCount> KeywordScales {0.6f, 0.75f, 0.89f, 1.0f, 1.2f, 1.5f, 2.0f, 3.0f};

    // Scaling small sizes makes text too small to read, so the browsers have the same tables of sizes for
    // `medium` sizes from 9px to 16px, a row for each.
    using KeywordSizes = Array<uint8, KeywordCount>;
    constexpr int32 SmallestTableMedium = 9;
    constexpr int32 LargestTableMedium = 16;
    using KeywordSizeTable = Array<KeywordSizes, LargestTableMedium - SmallestTableMedium + 1>;

    constexpr KeywordSizeTable StandardSizes {{
      {9, 9, 9, 9, 11, 14, 18, 27},
      {9, 9, 9, 10, 12, 15, 20, 30},
      {9, 9, 10, 11, 13, 17, 22, 33},
      {9, 9, 10, 12, 14, 18, 24, 36},
      {9, 10, 12, 13, 16, 20, 26, 39},
      {9, 10, 12, 14, 17, 21, 28, 42},
      {9, 10, 13, 15, 18, 23, 30, 45},
      {9, 10, 13, 16, 18, 24, 32, 48},
    }};

    constexpr KeywordSizeTable QuirksModeSizes {{
      {9, 9, 9, 9, 11, 14, 18, 28},
      {9, 9, 9, 10, 12, 15, 20, 31},
      {9, 9, 9, 11, 13, 17, 22, 34},
      {9, 9, 10, 12, 14, 18, 24, 37},
      {9, 9, 10, 13, 16, 20, 26, 40},
      {9, 9, 11, 14, 17, 21, 28, 42},
      {9, 10, 12, 15, 17, 23, 30, 45},
      {9, 10, 13, 16, 18, 24, 32, 48},
    }};

    KRYS_NODISCARD int32 MediumSize(bool isMonospace, const SettingsValues &settings) noexcept
    {
      return isMonospace ? settings.DefaultFixedFontSize : settings.DefaultFontSize;
    }

    KRYS_NODISCARD constexpr bool IsInTable(int32 medium) noexcept
    {
      return medium >= SmallestTableMedium && medium <= LargestTableMedium;
    }

    /// @brief The size of the keyword @p index places after `xx-small`.
    KRYS_NODISCARD float KeywordSize(size_t index, int32 medium, bool isQuirksMode) noexcept
    {
      if (!IsInTable(medium))
      {
        return KeywordScales[index] * static_cast<float>(medium);
      }
      const auto &table = isQuirksMode ? QuirksModeSizes : StandardSizes;
      return table[static_cast<size_t>(medium - SmallestTableMedium)][index];
    }
  }

  float ComputedFontSizeFromSpecifiedSize(float specifiedSize, bool isAbsoluteSize, float zoomFactor,
                                          MinimumFontSizeRule rule, const SettingsValues &settings) noexcept
  {
    // Pages hide text with a size of 0, so the minimums don't apply to it.
    if (std::abs(specifiedSize) < std::numeric_limits<float>::epsilon())
    {
      return 0.0f;
    }
    if (rule == MinimumFontSizeRule::None)
    {
      return specifiedSize;
    }

    auto minimum = static_cast<float>(settings.MinimumFontSize);
    if (rule == MinimumFontSizeRule::AbsoluteAndRelative)
    {
      // A page that gives a small size in absolute units means it.
      auto logicalMinimum = static_cast<float>(settings.MinimumLogicalFontSize);
      if (!isAbsoluteSize || specifiedSize >= logicalMinimum)
      {
        minimum = std::max(minimum, logicalMinimum);
      }
    }
    return std::min(std::max(specifiedSize * zoomFactor, minimum), MaximumAllowedFontSize);
  }

  ComputedFontSize ComputedFontSizeFromSpecifiedSize(float specifiedSize, bool isAbsoluteSize,
                                                     bool useSVGZoomRules, const ComputedStyle &style,
                                                     const Document &document) noexcept
  {
    const auto &settings = document.GetSettings().Values;
    if (useSVGZoomRules)
    {
      return {.Size = ComputedFontSizeFromSpecifiedSize(specifiedSize, isAbsoluteSize, 1.0f,
                                                        MinimumFontSizeRule::None, settings)};
    }
    // The text zoom is part of the computed size, so only the `zoom` property is given as the used zoom.
    const auto *frame = document.Frame();
    float textZoom = frame ? frame->TextZoomFactor() : 1.0f;
    return {.Size =
              ComputedFontSizeFromSpecifiedSize(specifiedSize, isAbsoluteSize, style.UsedZoom() * textZoom,
                                                MinimumFontSizeRule::AbsoluteAndRelative, settings),
            .UsedZoomFactor = style.UsedZoom()};
  }

  float ComputedFontSizeFromSpecifiedSizeForSVGInlineText(float specifiedSize, bool isAbsoluteSize,
                                                          float zoomFactor, const Document &document) noexcept
  {
    return ComputedFontSizeFromSpecifiedSize(specifiedSize, isAbsoluteSize, zoomFactor,
                                             MinimumFontSizeRule::Absolute, document.GetSettings().Values);
  }

  float FontSizeForKeyword(KeywordId keyword, bool isMonospace, const SettingsValues &settings,
                           bool isQuirksMode) noexcept
  {
    krys_debug_assert(keyword >= KeywordId::XxSmall && keyword <= KeywordId::XxxLarge);
    auto medium = MediumSize(isMonospace, settings);
    auto index = static_cast<size_t>(ToUnderlying(keyword) - ToUnderlying(KeywordId::XxSmall));
    auto size = KeywordSize(index, medium, isQuirksMode);
    // The table's sizes are all readable.
    return IsInTable(medium) ? size
                             : std::max({size, static_cast<float>(settings.MinimumLogicalFontSize), 1.0f});
  }

  float FontSizeForKeyword(KeywordId keyword, bool isMonospace, const Document &document) noexcept
  {
    return FontSizeForKeyword(keyword, isMonospace, document.GetSettings().Values, document.InQuirksMode());
  }

  int32 LegacyFontSizeForPixelSize(int32 pixelSize, bool isMonospace, const Document &document) noexcept
  {
    auto medium = MediumSize(isMonospace, document.GetSettings().Values);
    // Legacy size 1 is `x-small`, the second keyword, so each has the same number as its keyword's index.
    constexpr size_t LargestLegacySize = KeywordCount - 1;
    for (size_t legacySize = 1; legacySize < LargestLegacySize; ++legacySize)
    {
      auto size = KeywordSize(legacySize, medium, document.InQuirksMode());
      auto nextSize = KeywordSize(legacySize + 1, medium, document.InQuirksMode());
      if (static_cast<float>(pixelSize) < (size + nextSize) / 2)
      {
        return static_cast<int32>(legacySize);
      }
    }
    return static_cast<int32>(LargestLegacySize);
  }
}
