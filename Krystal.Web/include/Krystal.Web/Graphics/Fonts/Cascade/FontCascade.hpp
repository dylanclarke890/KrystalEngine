#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Segment.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeCharacters.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeDescription.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeFonts.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelector.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphBuffer.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include <cmath>

namespace krys::web
{
  class GraphicsContext;
  class Path;

  /// @brief How far a run's glyphs reach past its box on each side, in whole pixels.
  struct GlyphOverflow
  {
    LayoutUnit Left;
    LayoutUnit Right;
    LayoutUnit Top;
    LayoutUnit Bottom;

    /// @brief Whether `Top` and `Bottom` are the glyphs' ink extents from the baseline, rather than how far
    /// they reach past the font's ascent and descent.
    bool ComputeBounds {false};

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return !Left && !Right && !Top && !Bottom;
    }

    void ExtendTop(float top) noexcept
    {
      Top = std::max(Top, LayoutUnit(std::ceil(top)));
    }

    void ExtendBottom(float bottom) noexcept
    {
      Bottom = std::max(Bottom, LayoutUnit(std::ceil(bottom)));
    }

    /// @brief Whether the sides differ (`ComputeBounds` aside).
    KRYS_NODISCARD bool DiffersFrom(const GlyphOverflow &other) const noexcept
    {
      return Left != other.Left || Right != other.Right || Top != other.Top || Bottom != other.Bottom;
    }
  };

  /// @brief A typographic character of a run of text: what's shaped and moved as one, such as a letter with
  /// its accents, or a ligature.
  /// @see https://drafts.csswg.org/css-text-4/#typographic-character-unit
  struct TypographicCharacter
  {
    /// @brief The bytes of the run's text it shows.
    uint32 Start {0};
    uint32 End {0};

    /// @brief Where it starts from the run's left, and how wide it is, with the letter and word spacing on
    /// it.
    float Left {0};
    float Width {0};
  };

  /// @brief What text is drawn and measured with: a font description, the letter and word spacing, and the
  /// fonts the description resolves to with the document's font selector (shared by cascades with equal
  /// descriptions).
  /// @note Text is measured and drawn by advancing glyph by glyph (`WidthIterator`) when it needs nothing
  /// from shaping, else by shaping it (`ComplexTextController`).
  // FIXME: Display lists of text runs, for a glyph display list cache.
  class FontCascade final
  {
  public:
    using CodePath = TextCodePath;

    /// @brief What drawing does while a web font is loading: draw nothing, or draw with the fallback font.
    enum class CustomFontNotReadyAction : bool
    {
      DoNotPaintIfFontNotReady,
      UseFallbackIfFontNotReady,
    };

  private:
    enum class ForEmphasis : bool
    {
      No,
      Yes,
    };

    mutable FontCascadeDescription _fontDescription;
    float _letterSpacing {0};
    float _wordSpacing {0};
    mutable RefPtr<FontCascadeFonts> _fonts;
    mutable RefPtr<FontSelector> _fontSelector;

    /// @brief Changes whenever the fonts do, so caches keyed by cascade notice.
    mutable uint32 _generation {0};

    bool _useBackslashAsYenSymbol {false};
    bool _enableKerning {false};
    bool _requiresShaping {false};

    /// @brief `CanUseSimplifiedTextMeasuring`'s answers for Latin-1 characters in the auto variant.
    mutable Array<Maybe<bool>, 256> _simplifiedMeasuring;

  public:
    FontCascade() noexcept;

    explicit FontCascade(FontCascadeDescription &&description) noexcept;

    /// @brief A cascade for @p description, with @p other's spacing.
    FontCascade(FontCascadeDescription &&description, const FontCascade &other) noexcept;

    FontCascade(const FontCascade &other) noexcept;

    FontCascade &operator=(const FontCascade &other) noexcept;

    ~FontCascade() noexcept;

    /// @brief Whether both describe the same text with the same, current fonts.
    KRYS_NODISCARD bool operator==(const FontCascade &other) const noexcept;

#pragma region Fonts

    KRYS_NODISCARD const FontCascadeDescription &GetFontDescription() const noexcept
    {
      return _fontDescription;
    }

    /// @brief The description, for changes followed by `Update`.
    KRYS_NODISCARD FontCascadeDescription &MutableFontDescription() const noexcept
    {
      return _fontDescription;
    }

    KRYS_NODISCARD FontSelector *GetFontSelector() const noexcept
    {
      return _fontSelector.get();
    }

    KRYS_NODISCARD FontCascadeFonts *Fonts() const noexcept
    {
      return _fonts.get();
    }

    KRYS_NODISCARD uint32 Generation() const noexcept
    {
      return _generation;
    }

    /// @brief Resolves the fonts again, with @p fontSelector.
    void Update(RefPtr<FontSelector> &&fontSelector = nullptr) const noexcept;

    /// @brief Takes @p fonts as the cascade's (the font cache's resolution of its description).
    void UpdateFonts(Ref<FontCascadeFonts> &&fonts) const noexcept;

    /// @brief Whether the fonts are up to date with the font cache and @p fontSelector.
    KRYS_NODISCARD bool IsCurrent(const FontSelector &fontSelector) const noexcept;

    /// @brief The version of the font selector the fonts were resolved with, or 0 without one.
    KRYS_NODISCARD uint32 FontSelectorVersion() const noexcept;

    /// @brief The font of the first family that has a font, which the cascade's metrics come from.
    KRYS_NODISCARD Ref<const Font> PrimaryFont() const noexcept;

    KRYS_NODISCARD const FontMetrics &MetricsOfPrimaryFont() const noexcept
    {
      return PrimaryFont()->Metrics();
    }

    /// @brief Whether a web font of the families is still loading.
    KRYS_NODISCARD bool IsLoadingCustomFonts() const noexcept;

    /// @brief Whether the first family is one fixed pitch font.
    KRYS_NODISCARD bool IsFixedPitch() const noexcept;

    /// @brief The glyph and font to draw @p character with (mirrored if @p mirror), in @p variant's font.
    /// `AutoVariant` is small caps for lowercase letters when `font-variant-caps` is `small-caps`.
    KRYS_NODISCARD GlyphData
      GlyphDataForCharacter(char32 character, bool mirror, FontVariant variant = AutoVariant,
                            Maybe<ResolvedEmojiPolicy> resolvedEmojiPolicy = null) const noexcept;

    /// @brief The font for the first code point of @p text (UTF-8) that can draw all of it, or null if none
    /// can.
    KRYS_NODISCARD RefPtr<const Font> FontForCombiningCharacterSequence(utf8_stringview text) const noexcept;

#pragma endregion

#pragma region Description and spacing

    KRYS_NODISCARD float Size() const noexcept
    {
      return _fontDescription.ComputedSize;
    }

    KRYS_NODISCARD FontSelectionValue Weight() const noexcept
    {
      return _fontDescription.Selection.Weight;
    }

    KRYS_NODISCARD bool IsSmallCaps() const noexcept
    {
      return _fontDescription.Variants.Caps == FontVariantCaps::Small;
    }

    KRYS_NODISCARD const StringAtom &FirstFamily() const noexcept
    {
      return _fontDescription.FirstFamily();
    }

    KRYS_NODISCARD web::TextSpacingTrim GetTextSpacingTrim() const noexcept
    {
      return _fontDescription.SpacingTrim;
    }

    KRYS_NODISCARD web::TextAutospace GetTextAutospace() const noexcept
    {
      return _fontDescription.Autospace;
    }

    KRYS_NODISCARD float LetterSpacing() const noexcept
    {
      return _letterSpacing;
    }

    KRYS_NODISCARD float WordSpacing() const noexcept
    {
      return _wordSpacing;
    }

    void SetLetterSpacing(float spacing) noexcept
    {
      _letterSpacing = spacing;
    }

    void SetWordSpacing(float spacing) noexcept
    {
      _wordSpacing = spacing;
    }

    /// @brief Whether glyphs are kerned: `font-kerning: normal`, or `auto` unless `text-rendering` is
    /// `optimizeSpeed`.
    KRYS_NODISCARD bool EnableKerning() const noexcept
    {
      return _enableKerning;
    }

    /// @brief Whether text needs shaping for the description: font variants or features, or
    /// `text-rendering` other than `optimizeSpeed`.
    KRYS_NODISCARD bool RequiresShaping() const noexcept
    {
      return _requiresShaping;
    }

    /// @brief Works out `EnableKerning` again, after the description changed.
    void UpdateEnableKerning() noexcept;

    /// @brief Works out `RequiresShaping` again, after the description changed.
    void UpdateRequiresShaping() noexcept;

    /// @brief Whether the first family draws backslashes as yen signs (Japanese fonts such as MS Gothic), so
    /// text shows them as yen signs.
    KRYS_NODISCARD bool UseBackslashAsYenSymbol() const noexcept
    {
      return _useBackslashAsYenSymbol;
    }

    /// @brief Works out `UseBackslashAsYenSymbol` again, after the description's families changed.
    void UpdateUseBackslashAsYenSymbol() noexcept;

#pragma endregion

#pragma region Measuring

    /// @brief The width of @p run.
    /// @param fallbackFonts If not null, gets the fonts other than the primary font the run uses (on the
    /// complex path only).
    /// @param glyphOverflow If not null, set to how far the run's glyphs reach outside its box.
    KRYS_NODISCARD float Width(const TextRun &run, HashSet<RefPtr<const Font>> *fallbackFonts = nullptr,
                               GlyphOverflow *glyphOverflow = nullptr) const noexcept;

    KRYS_NODISCARD float Width(utf8_stringview text) const noexcept;

    KRYS_NODISCARD float WidthOfSpaceString() const noexcept
    {
      return Width(utf8_stringview {u8" "});
    }

    /// @brief The width of @p text, which must not need the complex path, cached by its text alone.
    KRYS_NODISCARD float WidthForTextUsingSimplifiedMeasuring(
      utf8_stringview text, text::TextDirection direction = text::TextDirection::LTR) const noexcept;

    /// @brief The width of @p run from byte offset @p from to @p to.
    /// @param outWidthBeforeRange Set to the width of the run before @p from.
    /// @param outWidthAfterRange Set to the width of the run after @p to.
    KRYS_NODISCARD float WidthOfTextRange(const TextRun &run, uint32 from, uint32 to,
                                          float &outWidthBeforeRange,
                                          float &outWidthAfterRange) const noexcept;

    /// @brief Whether @p character, in @p fontVariant, can be measured by the simplified inline text
    /// measuring: it needs nothing special from `WidthIterator`, and the primary font @p primaryFont draws
    /// it.
    KRYS_NODISCARD bool CanUseSimplifiedTextMeasuring(char32 character, FontVariant fontVariant,
                                                      bool whitespaceIsCollapsed,
                                                      const Font &primaryFont) const noexcept;

    /// @brief The code path @p run is measured on. @p from and @p to don't change it: drawing and
    /// selection measure the text before them too.
    KRYS_NODISCARD CodePath GetCodePath(const TextRun &run, Maybe<uint32> from = null,
                                        Maybe<uint32> to = null) const noexcept;

    /// @brief The byte offset in @p run of the character at @p position from its start edge.
    /// @param includePartialGlyphs Whether a position past a glyph's middle is after it.
    KRYS_NODISCARD int32 OffsetForPosition(const TextRun &run, float position,
                                           bool includePartialGlyphs) const noexcept;

    /// @brief Moves and sizes @p selectionRect to the text of @p run from byte offset @p from to @p to.
    void AdjustSelectionRectForText(const TextRun &run, LayoutRect &selectionRect, uint32 from = 0,
                                    Maybe<uint32> to = null) const noexcept;

    /// @brief The selection rect of each byte from @p from to @p to (a character's continuation bytes get
    /// empty rects at its end).
    KRYS_NODISCARD List<LayoutRect> CharacterSelectionRectsForText(const TextRun &run,
                                                                   const LayoutRect &selectionRect,
                                                                   uint32 from,
                                                                   Maybe<uint32> to) const noexcept;

    /// @brief The typographic characters of @p run, in the order of its text.
    KRYS_NODISCARD List<TypographicCharacter> TypographicCharacters(const TextRun &run) const noexcept;

    /// @brief The width of a tab at @p position: to the next tab stop of @p tabSize (counted in @p font's
    /// spaces), skipping one less than half a space away.
    KRYS_NODISCARD float TabWidth(const Font &font, const web::TabSize &tabSize,
                                  float position) const noexcept;

    /// @brief The advance of the `0` glyph, the `ch` unit, or 0.5em without one.
    KRYS_NODISCARD float ZeroWidth() const noexcept;

    /// @brief Whether the first family's average character width can be trusted: not one of the fonts
    /// known to give a bad one, whose width is the `0` glyph's instead.
    KRYS_NODISCARD bool HasValidAverageCharWidth() const noexcept;

    /// @brief Sets @p width to the primary font's average character width, rounded, if
    /// `HasValidAverageCharWidth`.
    KRYS_NODISCARD bool FastAverageCharWidthIfAvailable(float &width) const noexcept;

    KRYS_NODISCARD int32 EmphasisMarkAscent(const StringAtom &mark) const noexcept;

    KRYS_NODISCARD int32 EmphasisMarkDescent(const StringAtom &mark) const noexcept;

    KRYS_NODISCARD float FloatEmphasisMarkHeight(const StringAtom &mark) const noexcept;

#pragma endregion

#pragma region Drawing

    /// @brief Draws @p run from byte offset @p from to @p to at @p point (its start on the baseline).
    /// @return How far the first glyph drawn is from @p point (the width of the text before @p from).
    SizeF DrawText(GraphicsContext &context, const TextRun &run, const PointF &point, uint32 from = 0,
                   Maybe<uint32> to = null,
                   CustomFontNotReadyAction customFontNotReadyAction =
                     CustomFontNotReadyAction::DoNotPaintIfFontNotReady) const noexcept;

    /// @brief The outlines of the glyphs that DrawText() draws. Colour glyphs have none.
    KRYS_NODISCARD Path OutlineOf(const TextRun &run, const PointF &point, uint32 from = 0,
                                  Maybe<uint32> to = null) const noexcept;

    /// @brief A rectangle around the glyphs that DrawText() draws.
    KRYS_NODISCARD RectF InkBoundsOf(const TextRun &run, const PointF &point, uint32 from = 0,
                                     Maybe<uint32> to = null) const noexcept;

    /// @brief Draws @p mark over each character of @p run from byte offset @p from to @p to that can take
    /// one, @p point being the run's start on the baseline the marks are drawn on.
    void DrawEmphasisMarks(GraphicsContext &context, const TextRun &run, const StringAtom &mark,
                           const PointF &point, uint32 from = 0, Maybe<uint32> to = null) const noexcept;

    /// @brief Draws a single @p mark with its middle at @p point, on the baseline that's on.
    void DrawEmphasisMark(GraphicsContext &context, const StringAtom &mark,
                          const PointF &point) const noexcept;

    /// @brief Where @p run's glyphs, drawn from @p textOrigin, cross @p lineExtents (an underline or
    /// overline), as spans along the line from its left, for decorations that skip ink. CJK glyphs aren't
    /// skipped.
    KRYS_NODISCARD List<SegmentF>
      LineSegmentsForIntersectionsWithRect(const TextRun &run, const PointF &textOrigin,
                                           const RectF &lineExtents) const noexcept;

#pragma endregion

  private:
    KRYS_NODISCARD FontCascadeFonts &EnsureFonts() const noexcept;

    KRYS_NODISCARD const FontRanges &FallbackRangesAt(uint32 index) const noexcept;

    /// @brief Whether @p codePath's text is shaped: the complex path, and the simple paths when the
    /// description needs shaping (kerning, features, small caps or emoji).
    KRYS_NODISCARD bool IsShaped(CodePath codePath) const noexcept;

    KRYS_NODISCARD float Width(CodePath codePath, const TextRun &run,
                               HashSet<RefPtr<const Font>> *fallbackFonts = nullptr,
                               GlyphOverflow *glyphOverflow = nullptr) const noexcept;

    /// @brief The glyphs of @p run from byte offset @p from to @p to, in visual order, the initial advance
    /// being the width of the run before them.
    KRYS_NODISCARD GlyphBuffer LayoutText(CodePath codePath, const TextRun &run, uint32 from, uint32 to,
                                          ForEmphasis forEmphasis = ForEmphasis::No) const noexcept;

    KRYS_NODISCARD GlyphBuffer LayoutSimpleText(const TextRun &run, uint32 from, uint32 to,
                                                ForEmphasis forEmphasis) const noexcept;

    KRYS_NODISCARD GlyphBuffer LayoutComplexText(const TextRun &run, uint32 from, uint32 to,
                                                 ForEmphasis forEmphasis) const noexcept;

    /// @brief Draws @p glyphs from @p point (which includes their initial advance), a font's run at a time,
    /// and moves @p point's x past them.
    void DrawGlyphBuffer(GraphicsContext &context, const GlyphBuffer &glyphs, PointF &point,
                         CustomFontNotReadyAction customFontNotReadyAction) const noexcept;

    /// @brief The glyph of @p mark's first character in the emphasis mark font, or null.
    // FIXME: A mark of a complex script; none of the keyword marks is one.
    KRYS_NODISCARD Maybe<GlyphData> EmphasisMarkGlyph(const StringAtom &mark) const noexcept;
  };
}
