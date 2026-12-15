#pragma once

namespace krys::web::css
{
  // The fixed ratios between units.

  // A CSS inch is always 96 CSS pixels, whatever the device: a high-density screen scales the CSS pixel,
  // which the absolute units follow.
  // @see https://drafts.csswg.org/css-values-4/#absolute-lengths
  constexpr double pxPerInch = 96;
  constexpr double ptsPerInch = 72;
  constexpr double picasPerInch = 6;
  constexpr double mmPerInch = 25.4;
  constexpr double cmPerInch = 2.54;
  constexpr double qPerInch = mmPerInch * 4.0;
  constexpr double pxPerCm = pxPerInch / cmPerInch;
  constexpr double pxPerMm = pxPerInch / mmPerInch;
  constexpr double pxPerQ = pxPerInch / qPerInch;
  constexpr double pxPerPt = pxPerInch / ptsPerInch;
  constexpr double pxPerPc = pxPerInch / picasPerInch;
  /// @see https://drafts.csswg.org/css-values-4/#resolution
  constexpr double dppxPerX = 1.0;
  constexpr double dppxPerDpi = 1.0 / pxPerInch;
  constexpr double dppxPerDpcm = cmPerInch / pxPerInch;
  /// @see https://drafts.csswg.org/css-values-4/#time
  constexpr double secsPerMs = 1.0 / 1000.0;
  /// @see https://drafts.csswg.org/css-values-4/#frequency
  constexpr double hertzPerKilohertz = 1000.0;
}
