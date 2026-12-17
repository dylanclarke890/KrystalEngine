#include "Krystal.Web/CSS/Fonts/FontBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontKerning.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontOpticalSizing.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisSmallCaps.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSynthesisWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantCaps.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantEastAsian.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantEmoji.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantNumeric.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantPosition.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWidth.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/SVG/Computed/TextRendering.hpp"
#include "Krystal.Web/CSS/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::css
{
  template <typename TValue, typename... TMembers>
  void FontBuilder::Change(TValue value, TMembers... path) noexcept
  {
    // The description is shared with the parent's until something in it changes.
    if ((Description().*....*path) == value)
    {
      return;
    }
    (_context.Style().MutableFontDescriptionWithoutUpdate().*....*path) = krys::move(value);
    _isOutOfDate = true;
  }

  FontBuilder::FontBuilder(ComputationContext &context) noexcept
      : _context(context), _sizeIsForMonospace(Description().UseFixedDefaultSize())
  {
  }

  const FontCascadeDescription &FontBuilder::Description() const noexcept
  {
    return _context.Style().GetFontDescription();
  }

  void FontBuilder::Update() noexcept
  {
    auto &style = _context.Style();
    if (!_isOutOfDate && style.GetFontCascade().Fonts())
    {
      return;
    }

    MatchSizeToFamily();
    if (style.UsedZoom() != _context.ParentStyle().UsedZoom())
    {
      ChangeSize(Description().SpecifiedSize);
    }
    MatchOrientationToWritingMode();

    auto &font = style.MutableFontCascadeWithoutUpdate();
    font.UpdateUseBackslashAsYenSymbol();
    font.UpdateEnableKerning();
    font.UpdateRequiresShaping();

    // Spacing can be a percentage of the size, and turns ligatures off.
    style.SynchronizeLetterSpacingWithFontCascadeWithoutUpdate();
    style.SynchronizeWordSpacingWithFontCascadeWithoutUpdate();

    style.GetFontCascade().Update(ShareRefPtr<FontSelector>(&_context.GetDocument().GetFontSelector()));

    // `font-size-adjust: from-font` computes to a number, which finding the primary font replaces it with.
    // Descendants inherit the number.
    if (Description().SizeAdjust.ShouldResolveFromFont())
    {
      std::ignore = style.GetFontCascade().PrimaryFont();
    }

    _isOutOfDate = false;
  }

  void FontBuilder::Set(computed::ContentLanguage language) noexcept
  {
    // What text is shaped for is worked out from the locale as specified, so only that is compared.
    if (Description().Locale.Specified() != language.GetPlatform())
    {
      Change(FontLocale {language.TakePlatform()}, &FontDescription::Locale);
    }
  }

  void FontBuilder::Set(computed::FontFamily family) noexcept
  {
    Change(family.IsSpecifiedFont(), &FontCascadeDescription::IsSpecifiedFont);
    Change(family.TakePlatform(), &FontCascadeDescription::Families);
  }

  void FontBuilder::Set(computed::FontFeatureSettings settings) noexcept
  {
    Change(settings.TakePlatform(), &FontDescription::FeatureSettings);
  }

  void FontBuilder::Set(computed::FontKerning kerning) noexcept
  {
    Change(ConvertToPlatform(kerning), &FontCascadeDescription::FontKerning);
  }

  void FontBuilder::Set(computed::FontOpticalSizing sizing) noexcept
  {
    Change(ConvertToPlatform(sizing), &FontDescription::OpticalSizing);
  }

  void FontBuilder::Set(computed::FontPalette palette) noexcept
  {
    Change(palette.TakePlatform(), &FontDescription::Palette);
  }

  void FontBuilder::Set(computed::FontSizeAdjust adjust) noexcept
  {
    Change(adjust.Platform(), &FontDescription::SizeAdjust);
  }

  void FontBuilder::Set(computed::FontStyle style) noexcept
  {
    Change(style.PlatformSlope(), &FontDescription::Selection, &FontSelectionRequest::Slope);
    Change(style.PlatformAxis(), &FontDescription::StyleAxis);
  }

  void FontBuilder::Set(computed::FontSynthesisSmallCaps synthesis) noexcept
  {
    Change(ConvertToPlatform(synthesis), &FontDescription::Synthesis, &FontSynthesis::SmallCaps);
  }

  void FontBuilder::Set(computed::FontSynthesisStyle synthesis) noexcept
  {
    Change(ConvertToPlatform(synthesis), &FontDescription::Synthesis, &FontSynthesis::Style);
  }

  void FontBuilder::Set(computed::FontSynthesisWeight synthesis) noexcept
  {
    Change(ConvertToPlatform(synthesis), &FontDescription::Synthesis, &FontSynthesis::Weight);
  }

  void FontBuilder::Set(computed::FontVariantAlternates alternates) noexcept
  {
    Change(alternates.TakePlatform(), &FontDescription::Variants, &FontVariantSettings::Alternates);
  }

  void FontBuilder::Set(computed::FontVariantCaps caps) noexcept
  {
    Change(ConvertToPlatform(caps), &FontDescription::Variants, &FontVariantSettings::Caps);
  }

  void FontBuilder::Set(computed::FontVariantEastAsian eastAsian) noexcept
  {
    const auto &values = eastAsian.GetPlatform();
    Change(values.Variant, &FontDescription::Variants, &FontVariantSettings::EastAsianVariant);
    Change(values.Width, &FontDescription::Variants, &FontVariantSettings::EastAsianWidth);
    Change(values.Ruby, &FontDescription::Variants, &FontVariantSettings::EastAsianRuby);
  }

  void FontBuilder::Set(computed::FontVariantEmoji emoji) noexcept
  {
    Change(ConvertToPlatform(emoji), &FontDescription::Variants, &FontVariantSettings::Emoji);
  }

  void FontBuilder::Set(computed::FontVariantLigatures ligatures) noexcept
  {
    const auto &values = ligatures.GetPlatform();
    Change(values.Common, &FontDescription::Variants, &FontVariantSettings::CommonLigatures);
    Change(values.Discretionary, &FontDescription::Variants, &FontVariantSettings::DiscretionaryLigatures);
    Change(values.Historical, &FontDescription::Variants, &FontVariantSettings::HistoricalLigatures);
    Change(values.Contextual, &FontDescription::Variants, &FontVariantSettings::ContextualAlternates);
  }

  void FontBuilder::Set(computed::FontVariantNumeric numeric) noexcept
  {
    const auto &values = numeric.GetPlatform();
    Change(values.Figure, &FontDescription::Variants, &FontVariantSettings::NumericFigure);
    Change(values.Spacing, &FontDescription::Variants, &FontVariantSettings::NumericSpacing);
    Change(values.Fraction, &FontDescription::Variants, &FontVariantSettings::NumericFraction);
    Change(values.Ordinal, &FontDescription::Variants, &FontVariantSettings::NumericOrdinal);
    Change(values.SlashedZero, &FontDescription::Variants, &FontVariantSettings::NumericSlashedZero);
  }

  void FontBuilder::Set(computed::FontVariantPosition position) noexcept
  {
    Change(ConvertToPlatform(position), &FontDescription::Variants, &FontVariantSettings::Position);
  }

  void FontBuilder::Set(computed::FontVariationSettings settings) noexcept
  {
    Change(settings.TakePlatform(), &FontDescription::VariationSettings);
  }

  void FontBuilder::Set(computed::FontWeight weight) noexcept
  {
    Change(weight.Platform(), &FontDescription::Selection, &FontSelectionRequest::Weight);
  }

  void FontBuilder::Set(computed::FontWidth width) noexcept
  {
    Change(width.Platform(), &FontDescription::Selection, &FontSelectionRequest::Width);
  }

  void FontBuilder::Set(computed::TextAutospace autospace) noexcept
  {
    Change(ToPlatform<computed::TextAutospace> {}(autospace), &FontDescription::Autospace);
  }

  void FontBuilder::Set(computed::TextRendering rendering) noexcept
  {
    Change(ConvertToPlatform(rendering), &FontDescription::RenderingMode);
  }

  void FontBuilder::Set(computed::TextSpacingTrim trim) noexcept
  {
    Change(trim.Platform(), &FontDescription::SpacingTrim);
  }

  void FontBuilder::SetSizeKeyword(KeywordId size) noexcept
  {
    FontCascadeDescription keyword;
    keyword.SetKeywordSizeFromIdentifier(size);

    _sizeIsForMonospace = Description().UseFixedDefaultSize();
    Change(false, &FontCascadeDescription::IsAbsoluteSize);
    Change(keyword.KeywordSize, &FontCascadeDescription::KeywordSize);
    ChangeSize(FontSizeForKeyword(ToUnderlying(size), _sizeIsForMonospace, _context.GetDocument()));
  }

  void FontBuilder::SetAbsoluteSize(float size) noexcept
  {
    Change(true, &FontCascadeDescription::IsAbsoluteSize);
    Change(uint8 {0}, &FontCascadeDescription::KeywordSize);
    ChangeSize(size);
  }

  void FontBuilder::SetRelativeSize(float size) noexcept
  {
    // Like the size it's relative to, it's only right for the parent's family.
    const auto &parent = _context.ParentStyle().GetFontDescription();
    _sizeIsForMonospace = parent.UseFixedDefaultSize();
    Change(parent.IsAbsoluteSize, &FontCascadeDescription::IsAbsoluteSize);
    Change(uint8 {0}, &FontCascadeDescription::KeywordSize);
    ChangeSize(size);
  }

  void FontBuilder::InheritSize() noexcept
  {
    const auto &parent = _context.ParentStyle().GetFontDescription();
    _sizeIsForMonospace = parent.UseFixedDefaultSize();
    Change(parent.IsAbsoluteSize, &FontCascadeDescription::IsAbsoluteSize);
    Change(parent.KeywordSize, &FontCascadeDescription::KeywordSize);
    ChangeSize(parent.SpecifiedSize);
  }

  void FontBuilder::ChangeSize(float size) noexcept
  {
    auto computed =
      ComputedFontSizeFromSpecifiedSize(size, Description().IsAbsoluteSize, _context.UseSVGZoomRules(),
                                        &_context.Style(), _context.GetDocument());
    Change(size, &FontCascadeDescription::SpecifiedSize);
    Change(computed.Size, &FontDescription::ComputedSize);
    Change(computed.UsedZoomFactor, &FontDescription::UsedZoomFactor);
  }

  void FontBuilder::MatchSizeToFamily() noexcept
  {
    const auto &description = Description();
    bool isMonospace = description.UseFixedDefaultSize();
    if (description.IsAbsoluteSize || isMonospace == _sizeIsForMonospace)
    {
      return;
    }
    _sizeIsForMonospace = isMonospace;

    if (auto keyword = description.KeywordSizeAsIdentifier(); keyword != KeywordId::Invalid)
    {
      ChangeSize(FontSizeForKeyword(ToUnderlying(keyword), isMonospace, _context.GetDocument()));
      return;
    }

    const auto &settings = _context.GetDocument().GetSettings().Values;
    if (settings.DefaultFontSize && settings.DefaultFixedFontSize)
    {
      float ratio =
        static_cast<float>(settings.DefaultFixedFontSize) / static_cast<float>(settings.DefaultFontSize);
      ChangeSize(isMonospace ? description.SpecifiedSize * ratio : description.SpecifiedSize / ratio);
    }
  }

  void FontBuilder::MatchOrientationToWritingMode() noexcept
  {
    auto [orientation, glyphOrientation] = _context.Style().FontAndGlyphOrientation();
    Change(orientation, &FontDescription::Orientation);
    Change(glyphOrientation, &FontDescription::NonCJKOrientation);
  }
}
