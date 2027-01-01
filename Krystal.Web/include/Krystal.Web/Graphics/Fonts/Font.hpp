#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Text/Glyph.hpp"
#include "Krystal.Text/HarfBuzz.hpp"
#include "Krystal.Web/Graphics/Fonts/FontInstance.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"
#include "Krystal.Web/Graphics/Fonts/GlyphPage.hpp"
#include "Krystal.Web/Graphics/Fonts/OpenTypeMathData.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web
{
  struct FontDescription;

  /// @brief A font standing in for another to draw some characters: a smaller one for synthesised small caps,
  /// for emphasis marks, or for ideographs broken out of a vertical run.
  enum FontVariant : uint8
  {
    AutoVariant,
    NormalVariant,
    SmallCapsVariant,
    EmphasisMarkVariant,
    BrokenIdeographVariant,
  };

  /// @brief Where a font's face came from: a web font (`Remote`), or a face registered with or bundled in the
  /// font database (`Local`).
  enum class FontOrigin : bool
  {
    Remote,
    Local,
  };

  /// @brief Whether a font's glyphs are drawn. A font standing in for a web font that's still loading is
  /// invisible during the `font-display` block period.
  enum class FontVisibility : bool
  {
    Visible,
    Invisible,
  };

  /// @brief What a font is used as, beyond the instance it draws.
  struct FontOptions
  {
    FontOrigin Origin {FontOrigin::Local};

    /// @brief Whether the font stands in for a web font that's still loading.
    bool IsInterstitial {false};

    FontVisibility Visibility {FontVisibility::Visible};

    /// @brief Whether the font draws vertical text in another orientation than its run's, for the characters
    /// `text-orientation` sets upright or sideways.
    bool IsOrientationFallback {false};
  };

  /// @brief A `FontInstance` ready to draw text: its metrics, its glyphs for each character, their advances,
  /// bounds and outlines (each measured once, when first asked for), and the fonts derived from it.
  /// @note The font cache makes one per instance; derived fonts belong to the font they're made from.
  class Font : public RefCounted<Font>, public CanMakeWeakPtr<Font>
  {
    KRYS_NON_COPY_MOVABLE(Font);

    /// @brief The fonts made from this one, each when first asked for.
    enum class Derived : uint8
    {
      SmallCaps,
      EmphasisMark,
      BrokenIdeograph,
      VerticalRight,
      Upright,
      Invisible,
    };

    constexpr static uint32 DerivedCount = static_cast<uint32>(Derived::Invisible) + 1;

    /// @brief The characters `SupportsCodePoint` remembers the answer for: the controls and formatting
    /// characters the glyph pages don't map as the face does.
    constexpr static uint32 RememberedCodePointCount = 0x55;

  private:
    const FontInstance _instance;
    const FontOptions _options;
    FontMetrics _metrics;

    float _avgCharWidth {0};
    float _maxCharWidth {0};
    float _spaceWidth {0};
    text::Glyph _spaceGlyph {0};
    text::Glyph _zeroWidthSpaceGlyph {0};
    bool _isFixedPitch {false};
    bool _isUsedInFallbackFontCache {false};

    // Pages are made when first asked for; a page the face has no glyphs for stays null.
    mutable HashMap<uint32, RefPtr<GlyphPage>> _glyphPages;
    mutable Array<Maybe<bool>, RememberedCodePointCount> _supportsCodePoint;
    // Each glyph's advance, bounds and outline, measured when first asked for.
    mutable HashMap<text::Glyph, float> _widths;
    mutable HashMap<text::Glyph, RectF> _bounds;
    mutable HashMap<text::Glyph, Path> _paths;

    mutable Array<RefPtr<Font>, DerivedCount> _derived;
    mutable text::HbUniquePtr<hb_font_t> _harfBuzzFont;
    mutable Maybe<RefPtr<OpenTypeMathData>> _mathData;

    Font(const FontInstance &instance, FontOptions options) noexcept;

  public:
    ~Font() noexcept;

    KRYS_NODISCARD static Ref<Font> Create(const FontInstance &instance, FontOptions options = {}) noexcept;

    KRYS_NODISCARD const FontInstance &Instance() const noexcept
    {
      return _instance;
    }

    KRYS_NODISCARD FontOrigin GetOrigin() const noexcept
    {
      return _options.Origin;
    }

    KRYS_NODISCARD bool IsInterstitial() const noexcept
    {
      return _options.IsInterstitial;
    }

    KRYS_NODISCARD FontVisibility GetVisibility() const noexcept
    {
      return _options.Visibility;
    }

    KRYS_NODISCARD bool IsTextOrientationFallback() const noexcept
    {
      return _options.IsOrientationFallback;
    }

    /// @brief The family, size and synthetic styles, or `[custom font]` for a web font.
    KRYS_NODISCARD utf8_string Description() const noexcept;

#pragma region Metrics

    KRYS_NODISCARD const FontMetrics &Metrics() const noexcept
    {
      return _metrics;
    }

    /// @brief Pixels per design unit of the face.
    KRYS_NODISCARD float SizePerUnit() const noexcept
    {
      return _instance.Size / static_cast<float>(_metrics.UnitsPerEm ? _metrics.UnitsPerEm : 1);
    }

    /// @brief The advance of `0`, or the x-height without one: what `size` attributes count characters in.
    KRYS_NODISCARD float AvgCharWidth() const noexcept
    {
      return _avgCharWidth;
    }

    /// @brief An estimate of the widest character: the average width or the ascent, whichever is larger.
    KRYS_NODISCARD float MaxCharWidth() const noexcept
    {
      return _maxCharWidth;
    }

    KRYS_NODISCARD float SpaceWidth() const noexcept
    {
      return _spaceWidth;
    }

    KRYS_NODISCARD bool IsFixedPitch() const noexcept
    {
      return _isFixedPitch;
    }

#pragma endregion

#pragma region Glyphs

    KRYS_NODISCARD text::Glyph SpaceGlyph() const noexcept
    {
      return _spaceGlyph;
    }

    /// @brief Whether @p glyph is the face's zero width space, which is drawn with no advance. A face that
    /// draws it with its space glyph has none.
    KRYS_NODISCARD bool IsZeroWidthSpaceGlyph(text::Glyph glyph) const noexcept
    {
      return glyph && glyph == _zeroWidthSpaceGlyph;
    }

    /// @brief The page of glyphs @p pageNumber covers, or null if the face has none of them.
    KRYS_NODISCARD const GlyphPage *GetGlyphPage(uint32 pageNumber) const noexcept;

    KRYS_NODISCARD text::Glyph GlyphForCharacter(char32 character) const noexcept;

    KRYS_NODISCARD GlyphData GlyphDataForCharacter(char32 character) const noexcept;

    /// @brief Whether the face has @p character. Unlike `GlyphForCharacter`, characters the glyph pages draw
    /// as zero width spaces or spaces count only if the face itself has them.
    KRYS_NODISCARD bool SupportsCodePoint(char32 character) const noexcept;

    /// @brief Whether the face has @p character (with @p variation, if given).
    KRYS_NODISCARD bool FaceSupportsCodePoint(char32 character,
                                              Maybe<char32> variation = null) const noexcept;

    /// @brief Whether every code point of @p text (UTF-8) can be drawn with this font, variation sequences
    /// included.
    KRYS_NODISCARD bool CanRenderCombiningCharacterSequence(utf8_stringview text) const noexcept;

    /// @brief @p glyph's advance; zero for the zero width space glyph.
    KRYS_NODISCARD float WidthForGlyph(text::Glyph glyph) const noexcept;

    /// @brief @p glyph's ink bounds, from its origin on the baseline, with x running along the line and y
    /// towards its under side: down, or in a vertical font to the left.
    KRYS_NODISCARD RectF BoundsForGlyph(text::Glyph glyph) const noexcept;

    /// @brief Where @p glyph's origin goes from the pen as it's drawn upright on a line running down, as a
    /// vertical font's are: how far to the right and down, so that it's in the middle of the line, which is
    /// as far from the baseline as the middle of the font's ascent and descent.
    KRYS_NODISCARD PointF UprightGlyphOrigin(text::Glyph glyph) const noexcept;

    /// @brief @p glyph's outline at the font's size, with its origin on the baseline and y pointing down.
    KRYS_NODISCARD Path PathForGlyph(text::Glyph glyph) const noexcept;

    /// @brief The font to draw @p characterCluster (UTF-8) with when this font lacks it, or null if no font
    /// has it.
    KRYS_NODISCARD RefPtr<Font>
      FallbackFontForCharacterCluster(utf8_stringview characterCluster, const FontDescription &description,
                                      ResolvedEmojiPolicy resolvedEmojiPolicy) const noexcept;

    /// @brief The HarfBuzz font that shapes text with this font, at its size, or null if HarfBuzz can't read
    /// its face.
    KRYS_NODISCARD hb_font_t *HarfBuzzFont() const noexcept;

    /// @brief The face's OpenType MATH table, or null if it has none.
    KRYS_NODISCARD const OpenTypeMathData *MathData() const noexcept;

#pragma endregion

#pragma region Derived fonts

    /// @brief The font for @p variant.
    KRYS_NODISCARD const Font *VariantFont(const FontDescription &description,
                                           FontVariant variant) const noexcept;

    /// @brief The font synthesised small caps draw lowercase letters with: this one at 70%.
    KRYS_NODISCARD const Font *SmallCapsFont(const FontDescription &description) const noexcept;

    /// @brief The font emphasis marks are drawn with: this one at half size.
    KRYS_NODISCARD const Font *EmphasisMarkFont(const FontDescription &description) const noexcept;

    /// @brief The font for ideographs broken out of a vertical run.
    KRYS_NODISCARD const Font &BrokenIdeographFont() const noexcept;

    /// @brief The font that draws characters set sideways in vertical text: horizontal glyphs, rotated.
    KRYS_NODISCARD const Font &VerticalRightOrientationFont() const noexcept;

    /// @brief The font that draws characters set upright in vertical text.
    KRYS_NODISCARD const Font &UprightOrientationFont() const noexcept;

    /// @brief This font, interstitial and invisible: what draws a web font's characters during its block
    /// period.
    KRYS_NODISCARD const Font &InvisibleFont() const noexcept;

    /// @brief The font drawing full-width characters at half width, for `text-spacing-trim`, or null.
    /// @note FIXME: Half-width fonts (the face's `halt`/`hwid` features); there are none yet.
    KRYS_NODISCARD RefPtr<Font> HalfWidthFont() const noexcept
    {
      return nullptr;
    }

    /// @brief Whether `font-variant-caps` @p caps can be drawn without synthesis: every value but the small
    /// and petite caps ones.
    KRYS_NODISCARD static bool VariantCapsSupportedForSynthesis(FontVariantCaps caps) noexcept;

#pragma endregion

    void SetIsUsedInFallbackFontCache() noexcept
    {
      _isUsedInFallbackFontCache = true;
    }

    KRYS_NODISCARD bool IsUsedInFallbackFontCache() const noexcept
    {
      return _isUsedInFallbackFontCache;
    }

  private:
    /// @brief The derived font @p kind, made with @p make when first asked for.
    template <typename TMake>
    KRYS_NODISCARD const Font &DerivedFont(Derived kind, TMake make) const noexcept;

    /// @brief This font's instance at @p scale times its size, for `description`'s orientation.
    KRYS_NODISCARD Ref<Font> CreateScaledFont(const FontDescription &description, float scale) const noexcept;

    /// @brief @p glyph's advance, read from the face (`WidthForGlyph` caches it).
    KRYS_NODISCARD float MeasureGlyphWidth(text::Glyph glyph) const noexcept;

    /// @brief @p glyph's bounds, read from the face (`BoundsForGlyph` caches them).
    KRYS_NODISCARD RectF MeasureGlyphBounds(text::Glyph glyph) const noexcept;

    /// @brief @p glyph's outline, read from the face (`PathForGlyph` caches it).
    KRYS_NODISCARD Path MeasureGlyphPath(text::Glyph glyph) const noexcept;
  };

  inline GlyphData::GlyphData(text::Glyph glyph, const web::Font *font,
                              web::ColorGlyphType colorGlyphType) noexcept
      : Glyph(glyph), ColorGlyphType(colorGlyphType), Font(CreateWeakPtr(font))
  {
  }

  inline GlyphPage::GlyphPage(const web::Font &font) noexcept : _font(CreateWeakPtr(&font))
  {
  }

  inline GlyphData GlyphPage::GlyphDataForIndex(uint32 index) const noexcept
  {
    text::Glyph glyph = GlyphForIndex(index);
    auto colorGlyphType = ColorGlyphTypeForIndex(index);
    return GlyphData(glyph, glyph ? _font.get() : nullptr, colorGlyphType);
  }

  inline const Font &GlyphPage::GetFont() const noexcept
  {
    return *_font;
  }
}
