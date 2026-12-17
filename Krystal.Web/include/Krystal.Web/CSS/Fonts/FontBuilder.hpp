#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  struct FontCascadeDescription;
}

namespace krys::web::css::computed
{
  enum class FontKerning : uint8;
  enum class FontOpticalSizing : bool;
  enum class FontSynthesisSmallCaps : bool;
  enum class FontSynthesisStyle : bool;
  enum class FontSynthesisWeight : bool;
  enum class FontVariantCaps : uint8;
  enum class FontVariantEmoji : uint8;
  enum class FontVariantPosition : uint8;
  enum class TextRendering : uint8;

  struct ContentLanguage;
  struct FontFamily;
  struct FontFeatureSettings;
  struct FontPalette;
  struct FontSizeAdjust;
  struct FontStyle;
  struct FontVariantAlternates;
  struct FontVariantEastAsian;
  struct FontVariantLigatures;
  struct FontVariantNumeric;
  struct FontVariationSettings;
  struct FontWeight;
  struct FontWidth;
  struct TextAutospace;
  struct TextSpacingTrim;
}

namespace krys::web::css
{
  class ComputationContext;

  enum class KeywordId : uint16;

  /// @brief Builds the font of the style being built. The font properties are set here as they're applied, in
  /// any order, and `Update` then finds the font they describe.
  class FontBuilder
  {
    KRYS_NON_COPY_MOVABLE(FontBuilder);

  private:
    ComputationContext &_context;

    /// Whether the description has changed since the font was found.
    bool _isOutOfDate {false};

    /// Whether the size is right for a monospace family, whose default size differs from other families'.
    bool _sizeIsForMonospace;

  public:
    /// @param state The style being built, which already has the font it starts from.
    explicit FontBuilder(ComputationContext &context) noexcept;

    KRYS_NODISCARD const FontCascadeDescription &Description() const noexcept;

    KRYS_NODISCARD bool IsOutOfDate() const noexcept
    {
      return _isOutOfDate;
    }

    /// @brief Says that something else the font depends on has changed, such as the zoom or writing mode.
    void Invalidate() noexcept
    {
      _isOutOfDate = true;
    }

    /// @brief Finds the font again if it's out of date. Anything measured with it, such as `em`, needs this
    /// first.
    void Update() noexcept;

    void Set(computed::ContentLanguage) noexcept;

    void Set(computed::FontFamily) noexcept;

    void Set(computed::FontFeatureSettings) noexcept;

    void Set(computed::FontKerning) noexcept;

    void Set(computed::FontOpticalSizing) noexcept;

    void Set(computed::FontPalette) noexcept;

    void Set(computed::FontSizeAdjust) noexcept;

    void Set(computed::FontStyle) noexcept;

    void Set(computed::FontSynthesisSmallCaps) noexcept;

    void Set(computed::FontSynthesisStyle) noexcept;

    void Set(computed::FontSynthesisWeight) noexcept;

    void Set(computed::FontVariantAlternates) noexcept;

    void Set(computed::FontVariantCaps) noexcept;

    void Set(computed::FontVariantEastAsian) noexcept;

    void Set(computed::FontVariantEmoji) noexcept;

    void Set(computed::FontVariantLigatures) noexcept;

    void Set(computed::FontVariantNumeric) noexcept;

    void Set(computed::FontVariantPosition) noexcept;

    void Set(computed::FontVariationSettings) noexcept;

    void Set(computed::FontWeight) noexcept;

    void Set(computed::FontWidth) noexcept;

    void Set(computed::TextAutospace) noexcept;

    void Set(computed::TextRendering) noexcept;

    void Set(computed::TextSpacingTrim) noexcept;

    /// @brief Sets the size to a keyword from `xx-small` to `xxx-large`.
    void SetSizeKeyword(KeywordId size) noexcept;

    /// @brief Sets the size to @p size pixels, which the parent's font has no part in.
    void SetAbsoluteSize(float size) noexcept;

    /// @brief Sets the size to @p size pixels, which was worked out from the parent's size.
    void SetRelativeSize(float size) noexcept;

    void InheritSize() noexcept;

  private:
    /// @brief Sets the member of the description at the end of @p path, if it isn't @p value already.
    template <typename TValue, typename... TMembers>
    void Change(TValue value, TMembers... path) noexcept;

    /// @brief Sets the size before the zoom and minimum size apply to it, and the one after.
    void ChangeSize(float size) noexcept;

    void MatchSizeToFamily() noexcept;

    void MatchOrientationToWritingMode() noexcept;
  };
}
