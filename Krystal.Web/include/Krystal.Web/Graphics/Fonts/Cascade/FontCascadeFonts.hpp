#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontRanges.hpp"
#include "Krystal.Web/Graphics/Fonts/GlyphPage.hpp"
#include "Krystal.Web/Graphics/TextRuns/ShapedTextCache.hpp"
#include "Krystal.Web/Graphics/TextRuns/WidthCache.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web
{
  struct FontCascadeDescription;
  class FontSelector;

  /// @brief The fonts a cascade description resolves to, shared by the cascades with equal descriptions: each
  /// family's font ranges (resolved when first needed, then the font selector's fallback fonts), the primary
  /// font, and the glyph found for each character so far.
  /// @note The description and font selector are the cascade's, passed in rather than kept, as each cascade
  /// sharing these fonts has its own.
  class FontCascadeFonts : public RefCounted<FontCascadeFonts>
  {
    KRYS_NON_COPY_MOVABLE(FontCascadeFonts);

    /// @brief The glyphs of a page of characters (`GlyphPage::Size` of them). It starts as one font's page,
    /// and once a character needs a glyph from fallback, it holds each character's glyph and font itself.
    struct CachedPage
    {
      RefPtr<GlyphPage> FontPage;
      UniquePtr<Array<GlyphData, GlyphPage::Size>> Mixed;
    };

  private:
    /// @brief The font ranges resolved so far: the families' in order, then the font selector's fallback
    /// fonts.
    SmallList<FontRanges, 1> _ranges;

    /// @brief How many sources `_ranges` has used: the families, then the font selector's fallback fonts. A
    /// family without fonts is skipped, so this can run ahead of `_ranges`.
    uint32 _sourcesUsed {0};

    // One set of pages for each emoji policy, as it changes which font a character falls back to.
    Array<HashMap<uint32, CachedPage>, 3> _pages;

    /// @brief The fallback fonts glyphs were found in, kept alive while the pages refer to them.
    HashSet<RefPtr<Font>> _fallbackFonts;

    WidthCache _widthCache;

    ShapedTextCache _shapedText;

    WeakPtr<const Font> _primaryFont;

    Maybe<bool> _isFixedPitch;

    /// @brief The font cache's generation when these fonts were resolved.
    uint16 _generation {0};

    FontCascadeFonts() noexcept;

  public:
    ~FontCascadeFonts() noexcept;

    KRYS_NODISCARD static Ref<FontCascadeFonts> Create() noexcept
    {
      return AdoptRef(*new FontCascadeFonts());
    }

    /// @brief The font cache's generation these fonts were resolved in; they're stale once it changes.
    KRYS_NODISCARD uint16 Generation() const noexcept
    {
      return _generation;
    }

    /// @brief The font ranges at @p index: the families' that have fonts, in order, then the font selector's
    /// fallback fonts. Null past the last. Index 0 is never null: without a family that has fonts, it's the
    /// standard family's, or the last resort font.
    KRYS_NODISCARD const FontRanges &RangesAt(const FontCascadeDescription &description,
                                              FontSelector *fontSelector, uint32 index) noexcept;

    /// @brief The font the cascade's metrics come from: the first family's font for the space character, or
    /// the first loaded font when that one is still loading.
    KRYS_NODISCARD const Font &PrimaryFont(const FontCascadeDescription &description,
                                           FontSelector *fontSelector) noexcept;

    /// @brief Whether the first family is one fixed pitch font.
    KRYS_NODISCARD bool IsFixedPitch(const FontCascadeDescription &description,
                                     FontSelector *fontSelector) noexcept;

    /// @brief Whether a web font of the families resolved so far is still loading.
    KRYS_NODISCARD bool IsLoadingCustomFonts() const noexcept;

    /// @brief The glyph and font to draw @p character with: from the first font that has it, else from a
    /// fallback font, else none.
    KRYS_NODISCARD GlyphData GlyphDataForCharacter(char32 character,
                                                   const FontCascadeDescription &description,
                                                   FontSelector *fontSelector, FontVariant variant,
                                                   ResolvedEmojiPolicy resolvedEmojiPolicy) noexcept;

    KRYS_NODISCARD WidthCache &GetWidthCache() noexcept
    {
      return _widthCache;
    }

    KRYS_NODISCARD const WidthCache &GetWidthCache() const noexcept
    {
      return _widthCache;
    }

    KRYS_NODISCARD ShapedTextCache &ShapedText() noexcept
    {
      return _shapedText;
    }

    /// @brief Lets go of the fallback fonts, and of the pages that use them.
    void PruneFallbacks() noexcept;

  private:
    /// @brief The glyph for @p character from the first font from the ranges at @p firstIndex on that has
    /// it, in @p variant's font.
    KRYS_NODISCARD GlyphData GlyphDataForVariant(char32 character, const FontCascadeDescription &description,
                                                 FontSelector *fontSelector, FontVariant variant,
                                                 ResolvedEmojiPolicy resolvedEmojiPolicy,
                                                 uint32 firstIndex = 0) noexcept;

    /// @brief The glyph for @p character from the font the system fallback picks, invisible if @p invisible.
    KRYS_NODISCARD GlyphData GlyphDataFromFallbackFont(char32 character,
                                                       const FontCascadeDescription &description,
                                                       FontSelector *fontSelector, FontVariant variant,
                                                       ResolvedEmojiPolicy resolvedEmojiPolicy,
                                                       bool invisible) noexcept;

    /// @brief The ranges of the next family that has fonts, or null when no family is left.
    KRYS_NODISCARD FontRanges NextFamilyRanges(const FontCascadeDescription &description,
                                               FontSelector *fontSelector) noexcept;
  };
}
