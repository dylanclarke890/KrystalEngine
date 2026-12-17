#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"

/// The order a style's properties are applied in. Most can go in any order, but the values of these are
/// needed to compute other properties' values, so they're applied first, a list at a time.
namespace krys::web::css::property_order
{
  /// @brief What the font depends on, or needs no font itself.
  constexpr Array BeforeFont {
    // The `vi` and `vb` units, the sides that logical properties and positions are on, and the font's
    // orientation.
    PropertyId::WritingMode,
    PropertyId::Direction,
    PropertyId::TextOrientation,
    // The size of ruby text, and the writing mode of `inter-character` text.
    PropertyId::RubyPosition,
    // `font-size: math`.
    PropertyId::MathDepth,
    // Every length, the font's size included.
    PropertyId::Zoom,
    // `light-dark()` and the system colours.
    PropertyId::ColorScheme,
    // `-internal-auto-base()`.
    PropertyId::Appearance,
  };

  /// @brief What makes the font, which `em` and the other font-relative units measure.
  constexpr Array Font {
    PropertyId::FontFamily,
    PropertyId::FontFeatureSettings,
    PropertyId::FontKerning,
    PropertyId::FontOpticalSizing,
    PropertyId::FontPalette,
    PropertyId::FontSize,
    PropertyId::FontSizeAdjust,
    PropertyId::FontStyle,
    PropertyId::FontSynthesisSmallCaps,
    PropertyId::FontSynthesisStyle,
    PropertyId::FontSynthesisWeight,
    PropertyId::FontVariantAlternates,
    PropertyId::FontVariantCaps,
    PropertyId::FontVariantEastAsian,
    PropertyId::FontVariantEmoji,
    PropertyId::FontVariantLigatures,
    PropertyId::FontVariantNumeric,
    PropertyId::FontVariantPosition,
    PropertyId::FontVariationSettings,
    PropertyId::FontWeight,
    PropertyId::FontWidth,
    PropertyId::InternalLocale,
    PropertyId::TextAutospace,
    PropertyId::TextRendering,
    PropertyId::TextSpacingTrim,
    // Spacing turns ligatures off, but can be in `em`, so the rest of the font goes first.
    PropertyId::LetterSpacing,
    PropertyId::WordSpacing,
  };

  /// @brief The `lh` unit. It can be in `em`, so it needs the font.
  constexpr Array AfterFont {PropertyId::LineHeight};

  /// @brief The lists of images, which decide how many of the other background and mask properties' values
  /// are used.
  constexpr Array ListLengths {PropertyId::BackgroundImage, PropertyId::MaskImage};

  namespace detail
  {
    constexpr auto IsOrdered = []
    {
      Array<bool, TotalPropertyIdValues> isOrdered {};
      for (Span<const PropertyId> list :
           {Span<const PropertyId> {BeforeFont}, Span<const PropertyId> {Font},
            Span<const PropertyId> {AfterFont}, Span<const PropertyId> {ListLengths}})
      {
        for (auto id : list)
        {
          isOrdered[ToUnderlying(id)] = true;
        }
      }
      return isOrdered;
    }();
  }

  /// @brief Whether other properties' values can depend on @p id, which is then in one of the lists.
  KRYS_NODISCARD constexpr bool IsOrdered(PropertyId id) noexcept
  {
    return detail::IsOrdered[ToUnderlying(id)];
  }
}
