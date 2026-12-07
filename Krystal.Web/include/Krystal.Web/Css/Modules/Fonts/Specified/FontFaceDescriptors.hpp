#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'font-display'> = auto | block | swap | fallback | optional
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-display
  using FontDisplay =
    Variant<keywords::Auto, keywords::Block, keywords::Swap, keywords::Fallback, keywords::Optional>;

  // <'font-weight'> = auto | <font-weight-absolute>{1,2}
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-weight
  // FIXME: Add `auto`, and keywords in a range.
  using FontFaceWeight =
    Variant<keywords::Normal, keywords::Bold, FontWeightNumber, SpaceSeparatedPair<FontWeightNumber>>;

  // <'font-width'> = auto | <'font-width'>{1,2}
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-width
  // FIXME: Add `auto`, and keywords in a range.
  using FontFaceWidth =
    Variant<keywords::Normal, keywords::UltraCondensed, keywords::ExtraCondensed, keywords::Condensed,
            keywords::SemiCondensed, keywords::SemiExpanded, keywords::Expanded, keywords::ExtraExpanded,
            keywords::UltraExpanded, Percentage<NonNegative>, SpaceSeparatedPair<Percentage<NonNegative>>>;

  // <'font-style'> = auto | normal | italic | oblique [ <angle [-90deg,90deg]>{1,2} ]?
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-style
  // FIXME: Add `auto`.
  using FontFaceStyle = Variant<keywords::Normal, keywords::Italic, keywords::Oblique, FontObliqueWithAngle,
                                SpaceSeparatedTuple<keywords::Oblique, FontObliqueAngle, FontObliqueAngle>>;

  // <'size-adjust'> = <percentage [0,∞]>
  // https://drafts.csswg.org/css-fonts-5/#descdef-font-face-size-adjust
  using FontSizeAdjustPercentage = Percentage<NonNegative>;

  // <'font-family'> = <family-name>#, in @font-palette-values.
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-font-family
  using FontPaletteFamilies = CommaSeparatedList<FontFamilyName>;

  // <'base-palette'> = light | dark | <integer [0,∞]>
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-base-palette
  using BasePalette = Variant<keywords::Light, keywords::Dark, Integer<NonNegative>>;
}

namespace krys::web::css
{
  // Instantiated in FontFaceDescriptors.cpp.
  extern template class TypedValue<specified::FontFamilyName>;
  extern template class TypedValue<specified::FontDisplay>;
  extern template class TypedValue<specified::FontFaceWeight>;
  extern template class TypedValue<specified::FontFaceWidth>;
  extern template class TypedValue<specified::FontFaceStyle>;
  extern template class TypedValue<specified::FontSizeAdjustPercentage>;
  extern template class TypedValue<specified::FontPaletteFamilies>;
  extern template class TypedValue<specified::BasePalette>;
}
