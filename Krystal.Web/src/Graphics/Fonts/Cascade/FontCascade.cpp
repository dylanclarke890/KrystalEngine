#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Text/Bidi.hpp"
#include "Krystal.Text/CaseMapping.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCache.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief A generation no cascade has had yet.
    KRYS_NODISCARD uint32 NewCascadeGeneration() noexcept
    {
      static uint32 last = 0;
      return ++last;
    }

    // FIXME: `normal` and `unicode` should ask for the presentation Unicode gives each character.
    KRYS_NODISCARD ResolvedEmojiPolicy EmojiPolicyFor(FontVariantEmoji emoji) noexcept
    {
      switch (emoji)
      {
        case FontVariantEmoji::Text:    return ResolvedEmojiPolicy::RequireText;
        case FontVariantEmoji::Emoji:   return ResolvedEmojiPolicy::RequireEmoji;
        case FontVariantEmoji::Normal:
        case FontVariantEmoji::Unicode: break;
      }
      return ResolvedEmojiPolicy::NoPreference;
    }

    KRYS_NODISCARD bool OptimizesSpeed(const FontCascadeDescription &description) noexcept
    {
      return description.RenderingMode == TextRenderingMode::OptimizeSpeed;
    }

    KRYS_NODISCARD bool KernsFor(const FontCascadeDescription &description) noexcept
    {
      switch (description.FontKerning)
      {
        case Kerning::Normal:  return true;
        case Kerning::NoShift: return false;
        case Kerning::Auto:    break;
      }
      return !OptimizesSpeed(description);
    }

    KRYS_NODISCARD bool ShapesFor(const FontCascadeDescription &description) noexcept
    {
      return !description.Variants.IsAllNormal() || !description.FeatureSettings.empty()
             || !OptimizesSpeed(description);
    }

    KRYS_NODISCARD bool MatchesEmojiPolicy(const Font *font, ResolvedEmojiPolicy policy) noexcept
    {
      if (!font)
      {
        return false;
      }
      switch (policy)
      {
        case ResolvedEmojiPolicy::RequireEmoji: return font->Instance().HasColour();
        case ResolvedEmojiPolicy::RequireText:  return !font->Instance().HasColour();
        case ResolvedEmojiPolicy::NoPreference: break;
      }
      return true;
    }
  }

  FontCascade::FontCascade() noexcept = default;

  FontCascade::FontCascade(FontCascadeDescription &&description) noexcept
      : _fontDescription(krys::move(description)), _generation(NewCascadeGeneration())
  {
    _fontDescription.DisableLigaturesForSpacing = false;
    UpdateUseBackslashAsYenSymbol();
    UpdateEnableKerning();
    UpdateRequiresShaping();
  }

  FontCascade::FontCascade(FontCascadeDescription &&description, const FontCascade &other) noexcept
      : _fontDescription(krys::move(description)), _letterSpacing(other._letterSpacing),
        _wordSpacing(other._wordSpacing), _generation(NewCascadeGeneration())
  {
    UpdateUseBackslashAsYenSymbol();
    UpdateEnableKerning();
    UpdateRequiresShaping();
  }

  FontCascade::FontCascade(const FontCascade &other) noexcept
      : _fontDescription(other._fontDescription), _letterSpacing(other._letterSpacing),
        _wordSpacing(other._wordSpacing), _fonts(other._fonts), _fontSelector(other._fontSelector),
        _generation(other._generation), _useBackslashAsYenSymbol(other._useBackslashAsYenSymbol)
  {
    UpdateEnableKerning();
    UpdateRequiresShaping();
  }

  FontCascade &FontCascade::operator=(const FontCascade &other) noexcept
  {
    _fontDescription = other._fontDescription;
    _letterSpacing = other._letterSpacing;
    _wordSpacing = other._wordSpacing;
    _fonts = other._fonts;
    _fontSelector = other._fontSelector;
    _generation = other._generation;
    _useBackslashAsYenSymbol = other._useBackslashAsYenSymbol;
    _enableKerning = other._enableKerning;
    _requiresShaping = other._requiresShaping;
    _simplifiedMeasuring = {};
    return *this;
  }

  FontCascade::~FontCascade() noexcept = default;

  bool FontCascade::operator==(const FontCascade &other) const noexcept
  {
    // Cascades without fonts aren't equal to anything, as what they'd draw with isn't known yet.
    return _fontDescription == other._fontDescription && _letterSpacing == other._letterSpacing
           && _wordSpacing == other._wordSpacing && _fonts && _fonts == other._fonts
           && _fontSelector == other._fontSelector && FontSelectorVersion() == other.FontSelectorVersion()
           && _fonts->Generation() == other._fonts->Generation();
  }

#pragma region Fonts

  void FontCascade::Update(RefPtr<FontSelector> &&fontSelector) const noexcept
  {
    _fontSelector = krys::move(fontSelector);
    FontCache::Singleton().UpdateFontCascade(*this);
  }

  void FontCascade::UpdateFonts(Ref<FontCascadeFonts> &&fonts) const noexcept
  {
    // FIXME: Keep the generation when the fonts are the same.
    _fonts = krys::move(fonts);
    _generation = NewCascadeGeneration();
    _simplifiedMeasuring = {};
  }

  bool FontCascade::IsCurrent(const FontSelector &fontSelector) const noexcept
  {
    return _fonts && _fonts->Generation() == FontCache::Singleton().Generation()
           && FontSelectorVersion() == fontSelector.Version();
  }

  uint32 FontCascade::FontSelectorVersion() const noexcept
  {
    return _fontSelector ? _fontSelector->Version() : 0;
  }

  FontCascadeFonts &FontCascade::EnsureFonts() const noexcept
  {
    // Cascades are updated with their document's font selector before they're used.
    krys_debug_assert(_fonts);
    if (!_fonts)
    {
      Update(krys::move(_fontSelector));
    }
    return *_fonts;
  }

  const FontRanges &FontCascade::FallbackRangesAt(uint32 index) const noexcept
  {
    return EnsureFonts().RangesAt(_fontDescription, _fontSelector.get(), index);
  }

  Ref<const Font> FontCascade::PrimaryFont() const noexcept
  {
    const auto &font = EnsureFonts().PrimaryFont(_fontDescription, _fontSelector.get());
    // `font-size-adjust: from-font` takes the first available font's aspect value.
    _fontDescription.ResolveFontSizeAdjustFromFontIfNeeded(font);
    return ShareRef(font);
  }

  bool FontCascade::IsLoadingCustomFonts() const noexcept
  {
    return _fonts && _fonts->IsLoadingCustomFonts();
  }

  bool FontCascade::IsFixedPitch() const noexcept
  {
    return EnsureFonts().IsFixedPitch(_fontDescription, _fontSelector.get());
  }

  GlyphData FontCascade::GlyphDataForCharacter(char32 character, bool mirror, FontVariant variant,
                                               Maybe<ResolvedEmojiPolicy> resolvedEmojiPolicy) const noexcept
  {
    if (variant == AutoVariant)
    {
      variant = NormalVariant;
      // Synthesised small caps draw lowercase letters as smaller capitals.
      if (IsSmallCaps())
      {
        if (const char32 upper = text::SimpleUppercase(character); upper != character)
        {
          character = upper;
          variant = SmallCapsVariant;
        }
      }
    }
    if (mirror)
    {
      character = text::MirroredCharacter(character);
    }
    return EnsureFonts().GlyphDataForCharacter(
      character, _fontDescription, _fontSelector.get(), variant,
      resolvedEmojiPolicy.value_or(EmojiPolicyFor(_fontDescription.Variants.Emoji)));
  }

  RefPtr<const Font> FontCascade::FontForCombiningCharacterSequence(utf8_stringview text) const noexcept
  {
    krys_debug_assert(!text.empty());
    text::CodePointIterator rest {text};
    const char32 base = *rest;
    ++rest;
    const bool isSingleCodePoint = rest.AtEnd();

    // A variation selector after the base asks for its emoji or text presentation. Fallback works a
    // character at a time, so an emoji font is found by asking for an emoji (a cat) instead of the base.
    auto policy = EmojiPolicyFor(_fontDescription.Variants.Emoji);
    bool forceEmojiFont = policy == ResolvedEmojiPolicy::RequireEmoji;
    if (!isSingleCodePoint && *rest == text::EmojiVariationSelector)
    {
      policy = ResolvedEmojiPolicy::RequireEmoji;
      forceEmojiFont = true;
    }
    else if (!isSingleCodePoint && *rest == text::TextVariationSelector)
    {
      policy = ResolvedEmojiPolicy::RequireText;
      forceEmojiFont = false;
    }
    constexpr char32 Cat = 0x1F408;
    const auto baseGlyph = GlyphDataForCharacter(forceEmojiFont ? Cat : base, false, NormalVariant, policy);
    if (!baseGlyph.Glyph)
    {
      return nullptr;
    }
    const Font *baseFont = baseGlyph.Font.get();
    if (isSingleCodePoint && !forceEmojiFont && MatchesEmojiPolicy(baseFont, policy))
    {
      return ShareRefPtr(baseFont);
    }

    // The first font in the cascade with the base character that can draw the whole sequence. Private use
    // characters only come from the families named.
    bool triedBaseFont = false;
    for (uint32 index = 0; !FallbackRangesAt(index).IsNull(); ++index)
    {
      const auto &ranges = FallbackRangesAt(index);
      if (ranges.IsGenericFontFamily() && text::IsPrivateUseAreaCharacter(base))
      {
        continue;
      }
      const Font *font = ranges.FontForCharacter(base);
      if (!MatchesEmojiPolicy(font, policy))
      {
        continue;
      }
      triedBaseFont |= font == baseFont;
      if (font->CanRenderCombiningCharacterSequence(text))
      {
        return ShareRefPtr(font);
      }
    }
    if (!triedBaseFont && baseFont && baseFont->CanRenderCombiningCharacterSequence(text))
    {
      return ShareRefPtr(baseFont);
    }

    // Last, a fallback font for the whole sequence, if it has more than default ignorable characters after
    // the base.
    bool hasMoreToDraw = false;
    for (; !rest.AtEnd() && !hasMoreToDraw; ++rest)
    {
      hasMoreToDraw = !text::IsDefaultIgnorableCodePoint(*rest);
    }
    if (hasMoreToDraw)
    {
      const auto preferColour = policy == ResolvedEmojiPolicy::RequireEmoji
                                  ? FontCache::PreferColoredFont::Yes
                                  : FontCache::PreferColoredFont::No;
      if (auto font =
            FontCache::Singleton().FallbackForCharacterCluster(_fontDescription, preferColour, text);
          font && font->CanRenderCombiningCharacterSequence(text))
      {
        return font;
      }
    }
    return nullptr;
  }

#pragma endregion

#pragma region Description and spacing

  void FontCascade::UpdateEnableKerning() noexcept
  {
    _enableKerning = KernsFor(_fontDescription);
  }

  void FontCascade::UpdateRequiresShaping() noexcept
  {
    _requiresShaping = ShapesFor(_fontDescription);
  }

  void FontCascade::UpdateUseBackslashAsYenSymbol() noexcept
  {
    _useBackslashAsYenSymbol =
      FontCache::Singleton().UseBackslashAsYenSignForFamily(_fontDescription.FirstFamily());
  }

#pragma endregion
}
