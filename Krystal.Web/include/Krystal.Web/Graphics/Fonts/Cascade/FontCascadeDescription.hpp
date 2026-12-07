#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Strings/StringAtom.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"

namespace krys::web
{
  class Font;

  /// @brief A cascade's font description: what `FontDescription` asks of each font, with the `font-family`
  /// list and what the computed size was computed from.
  struct FontCascadeDescription : FontDescription
  {
    /// @brief The `font-family` list, generic families included. Never empty: without a family it's one null
    /// name.
    List<StringAtom> Families {null};

    /// @brief The `font-size` before the minimum font size and zoom.
    float SpecifiedSize {0};

    /// @brief Whether `font-size` is a length rather than a keyword or relative size.
    bool IsAbsoluteSize {false};

    /// @brief The size keyword `font-size` is (`xx-small` is 1, up to `xxx-large` at 8), or 0. Keyword sizes
    /// follow the families, as monospace's default size differs.
    uint8 KeywordSize {0};

    /// @brief Whether the first family is one the document names, rather than a generic family.
    bool IsSpecifiedFont {false};

    /// @brief The `font-kerning`.
    Kerning FontKerning {Kerning::Auto};

    KRYS_NODISCARD bool operator==(const FontCascadeDescription &) const noexcept = default;

    KRYS_NODISCARD const StringAtom &FirstFamily() const noexcept
    {
      return Families[0];
    }

    /// @brief Whether the only family is `monospace`, whose default size is the fixed one.
    KRYS_NODISCARD bool UseFixedDefaultSize() const noexcept;

    /// @brief `KeywordSize` as its keyword, or `Invalid` without one.
    KRYS_NODISCARD css::ValueId KeywordSizeAsIdentifier() const noexcept;

    /// @brief Sets `KeywordSize` from a `font-size` keyword, or to 0 for `Invalid`.
    void SetKeywordSizeFromIdentifier(css::ValueId identifier) noexcept;

    /// @brief The weight `font-weight: lighter` gives under this one.
    KRYS_NODISCARD FontSelectionValue LighterWeight() const noexcept
    {
      return LighterWeight(Selection.Weight);
    }

    /// @brief The weight `font-weight: bolder` gives under this one.
    KRYS_NODISCARD FontSelectionValue BolderWeight() const noexcept
    {
      return BolderWeight(Selection.Weight);
    }

    /// @see https://drafts.csswg.org/css-fonts-4/#relative-weights
    KRYS_NODISCARD static FontSelectionValue LighterWeight(FontSelectionValue weight) noexcept;

    /// @see https://drafts.csswg.org/css-fonts-4/#relative-weights
    KRYS_NODISCARD static FontSelectionValue BolderWeight(FontSelectionValue weight) noexcept;

    /// @brief Resolves `font-size-adjust: from-font` to @p font's aspect value for its metric, which is then
    /// its computed value. Nothing changes if it's already resolved or the font lacks the metric.
    void ResolveFontSizeAdjustFromFontIfNeeded(const Font &font) noexcept;
  };

  /// @brief Whether @p a and @p b name the same family: family names match ASCII case-insensitively.
  KRYS_NODISCARD bool FamilyNamesAreEqual(const StringAtom &a, const StringAtom &b) noexcept;

  /// @brief A hash of @p family that agrees with `FamilyNamesAreEqual`.
  KRYS_NODISCARD size_t FamilyNameHash(const StringAtom &family) noexcept;

  /// @brief @p family in the case family names are compared in.
  KRYS_NODISCARD utf8_string FoldedFamilyName(utf8_stringview family) noexcept;
}
