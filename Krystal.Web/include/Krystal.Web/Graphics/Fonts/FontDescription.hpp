#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/StringAtom.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Text/Script.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Range.hpp"
#include "Krystal.Web/Graphics/Fonts/FontPalette.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelectionAlgorithm.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSizeAdjust.hpp"
#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"

namespace krys::web
{
  /// @brief The `font-synthesis` longhands: which styles may be drawn onto a face that lacks them.
  /// @see https://drafts.csswg.org/css-fonts-4/#font-synthesis
  struct FontSynthesis
  {
    FontSynthesisLonghandValue Weight {FontSynthesisLonghandValue::Auto};
    FontSynthesisLonghandValue Style {FontSynthesisLonghandValue::Auto};
    FontSynthesisLonghandValue SmallCaps {FontSynthesisLonghandValue::Auto};

    KRYS_NODISCARD constexpr bool operator==(const FontSynthesis &) const noexcept = default;

    KRYS_NODISCARD constexpr bool AllowsWeight() const noexcept
    {
      return Weight == FontSynthesisLonghandValue::Auto;
    }

    KRYS_NODISCARD constexpr bool AllowsStyle() const noexcept
    {
      return Style == FontSynthesisLonghandValue::Auto;
    }

    KRYS_NODISCARD constexpr bool AllowsSmallCaps() const noexcept
    {
      return SmallCaps == FontSynthesisLonghandValue::Auto;
    }
  };

  /// @brief The language text is in, as `lang` gives it, and what fonts are chosen and text shaped for.
  class FontLocale
  {
  private:
    StringAtom _specified {null};
    StringAtom _computed {null};
    text::Script _script {text::Script::Common};

  public:
    FontLocale() noexcept = default;

    /// @brief The locale @p specified names. Chinese (the Han script) is narrowed to the variant the user
    /// prefers, as fonts for it differ.
    explicit FontLocale(StringAtom specified) noexcept;

    KRYS_NODISCARD bool operator==(const FontLocale &) const noexcept = default;

    /// @brief The locale as specified, for what's exposed to documents.
    KRYS_NODISCARD const StringAtom &Specified() const noexcept
    {
      return _specified;
    }

    /// @brief The locale to shape text and fall back to fonts for.
    KRYS_NODISCARD const StringAtom &Computed() const noexcept
    {
      return _computed;
    }

    /// @brief The script the locale is written in, which generic families choose fonts for.
    KRYS_NODISCARD text::Script Script() const noexcept
    {
      return _script;
    }
  };

  /// @brief The font a run of text asks for, as its computed style gives it: size, the weight, width and
  /// slope to select faces by, variants and features, locale and rendering options. Families and the
  /// specified size are `FontCascadeDescription`'s.
  struct FontDescription
  {
    /// @brief The size in pixels, after the minimum font size and zoom.
    float ComputedSize {0};

    /// @brief The zoom `ComputedSize` includes.
    float UsedZoomFactor {1};

    /// @brief The `font-weight`, `font-width` and `font-style` faces are selected by.
    FontSelectionRequest Selection {NormalWeightValue(), NormalWidthValue(), null};

    /// @brief Whether an oblique `font-style` is drawn with the `slnt` axis or `ital`.
    FontStyleAxis StyleAxis {FontStyleAxis::slnt};

    FontSynthesis Synthesis;

    /// @brief The `font-variant` longhands.
    FontVariantSettings Variants;

    /// @brief The `font-feature-settings`.
    FontFeatureSettings FeatureSettings;

    /// @brief The `font-variation-settings`.
    FontVariationSettings VariationSettings;

    FontOpticalSizing OpticalSizing {FontOpticalSizing::Auto};

    FontPalette Palette {FontPalette::Type::Normal, null};

    FontSizeAdjust SizeAdjust;

    FontLocale Locale;

    /// @brief Whether the text runs along a horizontal or vertical line.
    FontOrientation Orientation {FontOrientation::Horizontal};

    /// @brief How vertical text sets characters other than ideographs.
    NonCJKGlyphOrientation NonCJKOrientation {NonCJKGlyphOrientation::Mixed};

    /// @brief The width glyphs are drawn at, for `text-combine-upright`.
    FontWidthVariant WidthVariant {FontWidthVariant::RegularWidth};

    /// @brief The `text-rendering`.
    TextRenderingMode RenderingMode {TextRenderingMode::Auto};

    TextSpacingTrim SpacingTrim;

    TextAutospace Autospace;

    /// @brief Whether ligatures are off because `letter-spacing` isn't zero.
    bool DisableLigaturesForSpacing {false};

    /// @brief Whether zoom is applied when values are evaluated rather than when they're computed, so
    /// unzoomed sizes can be asked for.
    bool EvaluationTimeZoomEnabled {false};

    KRYS_NODISCARD bool operator==(const FontDescription &) const noexcept = default;

    void SetComputedSize(float size, float zoom = 1) noexcept
    {
      ComputedSize = size;
      UsedZoomFactor = zoom;
    }

    KRYS_NODISCARD float UnzoomedComputedSize() const noexcept
    {
      return ComputedSize / UsedZoomFactor;
    }

    /// @brief The computed size, unzoomed if @p option asks for it and zoom is applied at evaluation.
    KRYS_NODISCARD float ComputedSizeForRangeZoomOption(css::RangeZoomOptions option) const noexcept
    {
      return EvaluationTimeZoomEnabled && option == css::RangeZoomOptions::Unzoomed ? UnzoomedComputedSize()
                                                                                    : ComputedSize;
    }

    /// @brief The computed size scaled by an `@font-face` rule's `size-adjust`, @p fontFaceSizeAdjust. With
    /// a `font-size-adjust`, the size is left alone, as `ApplyFontSizeAdjust` sizes the font afterwards
    /// anyway.
    KRYS_NODISCARD float AdjustedSizeForFontFace(float fontFaceSizeAdjust) const noexcept
    {
      return SizeAdjust.Value ? ComputedSize : fontFaceSizeAdjust * ComputedSize;
    }
  };
}
