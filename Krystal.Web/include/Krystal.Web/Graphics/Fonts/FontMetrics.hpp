#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  /// @brief The baseline a font's ascent and descent are measured from.
  enum class FontBaseline : uint8
  {
    Alphabetic,
    Ideographic,
    Central,
  };

  /// @brief A font's vertical and reference metrics at its size, in pixels. The optional ones are missing
  /// when the face doesn't give them.
  struct FontMetrics
  {
    /// @brief The face's design units per em, which its OpenType tables measure in.
    uint32 UnitsPerEm {1'000};

    /// @brief How far the font reaches above the alphabetic baseline.
    float Ascent {0};

    /// @brief How far the font reaches below the alphabetic baseline.
    float Descent {0};

    /// @brief The gap the face asks for between lines.
    float LineGap {0};

    /// @brief The distance from one line's baseline to the next: the ascent, descent and line gap, each
    /// rounded.
    float LineSpacing {0};

    Maybe<float> XHeight;

    Maybe<float> CapHeight;

    /// @brief The advance of `0`, the `ch` unit.
    Maybe<float> ZeroWidth;

    /// @brief The advance of 水 (U+6C34), the `ic` unit.
    Maybe<float> IdeogramWidth;

    /// @brief Where an underline goes, below the baseline.
    Maybe<float> UnderlinePosition;

    Maybe<float> UnderlineThickness;

    KRYS_NODISCARD float Height() const noexcept
    {
      return Ascent + Descent;
    }

    /// @brief The ascent measured from @p baseline: the alphabetic baseline's own, or half the height from
    /// a centred one.
    KRYS_NODISCARD float AscentAbove(FontBaseline baseline) const noexcept
    {
      return baseline == FontBaseline::Alphabetic ? Ascent : Height() / 2;
    }

    /// @brief The descent measured from @p baseline: the alphabetic baseline's own, or half the height from
    /// a centred one.
    KRYS_NODISCARD float DescentBelow(FontBaseline baseline) const noexcept
    {
      return baseline == FontBaseline::Alphabetic ? Descent : Height() / 2;
    }

    // The rounded metrics are what lines are laid out with, so that a line's parts land on whole pixels.

    /// @brief The ascent from @p baseline, rounded (and never negative). From a centred baseline, the
    /// rounded height's larger half.
    KRYS_NODISCARD int32 RoundedAscent(FontBaseline baseline = FontBaseline::Alphabetic) const noexcept
    {
      if (baseline == FontBaseline::Alphabetic)
      {
        return std::max(static_cast<int32>(std::lround(Ascent)), 0);
      }
      return RoundedHeight() - RoundedHeight() / 2;
    }

    /// @brief The descent from @p baseline, rounded. From a centred baseline, the rounded height's smaller
    /// half.
    KRYS_NODISCARD int32 RoundedDescent(FontBaseline baseline = FontBaseline::Alphabetic) const noexcept
    {
      if (baseline == FontBaseline::Alphabetic)
      {
        return static_cast<int32>(std::lround(Descent));
      }
      return RoundedHeight() / 2;
    }

    KRYS_NODISCARD int32 RoundedHeight() const noexcept
    {
      return RoundedAscent() + RoundedDescent();
    }

    KRYS_NODISCARD int32 RoundedLineGap() const noexcept
    {
      return static_cast<int32>(std::lround(LineGap));
    }

    KRYS_NODISCARD int32 RoundedLineSpacing() const noexcept
    {
      return static_cast<int32>(std::lround(LineSpacing));
    }

    KRYS_NODISCARD int32 RoundedCapHeight() const noexcept
    {
      return static_cast<int32>(std::lround(CapHeight.value_or(0.f)));
    }

    /// @brief Whether lines laid out with @p other would be as tall: the same rounded ascent, descent and
    /// line gap.
    KRYS_NODISCARD bool HasSameRoundedLineMetrics(const FontMetrics &other) const noexcept
    {
      return RoundedAscent() == other.RoundedAscent() && RoundedDescent() == other.RoundedDescent()
             && RoundedLineGap() == other.RoundedLineGap();
    }
  };
}
