#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Text/FontFace.hpp"
#include "Krystal.Text/FreeTypeFace.hpp"
#include "Krystal.Web/Graphics/Fonts/FontFeatureValues.hpp"
#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web
{
  class FontCreationContext;
  struct FontDescription;
  struct FontSizeAdjust;

  /// @brief A face at a size, with everything else that changes how its glyphs come out. A `Font` is made
  /// from one, and the font cache keeps one `Font` per distinct instance, so equal instances draw alike.
  struct FontInstance
  {
    /// @brief The face; null only in an empty instance.
    RefPtr<text::FreeTypeFace> Face;

    /// @brief Pixels per em.
    float Size {0};

    /// @brief The bold and oblique drawn onto the face because its family has no bold or italic face.
    text::SyntheticStyle Synthetic;

    FontOrientation Orientation {FontOrientation::Horizontal};

    /// @brief The width glyphs are drawn at, for `text-combine-upright`.
    FontWidthVariant WidthVariant {FontWidthVariant::RegularWidth};

    /// @brief The used `text-rendering`.
    TextRenderingMode RenderingMode {TextRenderingMode::Auto};

    /// @brief The `font-feature-settings` descriptor of the `@font-face` rule the face came from.
    FontFeatureSettings FontFaceFeatures;

    /// @brief The `@font-feature-values` of the face's family, for `font-variant-alternates`.
    RefPtr<FontFeatureValues> FeatureValues;

    /// @brief The palette colour glyphs are drawn in, from `font-palette`.
    text::FacePalette Palette;

    KRYS_NODISCARD bool operator==(const FontInstance &) const noexcept = default;

    KRYS_NODISCARD size_t Hash() const noexcept;

    /// @brief How Krystal.Text draws the face: its synthetic styles and palette.
    KRYS_NODISCARD text::FontFaceOptions FaceOptions() const noexcept
    {
      return {.Synthetic = Synthetic, .Palette = Palette};
    }

    KRYS_NODISCARD bool IsFixedPitch() const noexcept
    {
      return Face && Face->IsFixedPitch();
    }

    /// @brief Whether the face has colour glyphs, as emoji fonts do.
    KRYS_NODISCARD bool HasColour() const noexcept
    {
      return Face && Face->HasColour();
    }

    /// @brief The face's family name, or empty without a face.
    KRYS_NODISCARD utf8_string FamilyName() const noexcept;

    /// @brief The family, size and synthetic styles, as dumps show them (`Ahem 16px synthetic-bold`).
    KRYS_NODISCARD utf8_string Description() const noexcept;
  };

  /// @brief Gives @p instance what the rules naming its face say: the `@font-face` rule's features, the
  /// family's `@font-feature-values`, and the palette of @p description's `font-palette` (with the
  /// `@font-palette-values` it names).
  /// @see https://drafts.csswg.org/css-fonts-4/#font-palette-prop
  void ApplyFontFaceRules(FontInstance &instance, const FontDescription &description,
                          const FontCreationContext &context) noexcept;

  /// @brief Resizes @p instance so that the metric @p fontSizeAdjust names is its aspect value times
  /// @p computedSize. Nothing changes without a value, or when the face lacks the metric.
  /// @see https://drafts.csswg.org/css-fonts-5/#font-size-adjust-prop
  void ApplyFontSizeAdjust(FontInstance &instance, const FontSizeAdjust &fontSizeAdjust,
                           float computedSize) noexcept;
}
