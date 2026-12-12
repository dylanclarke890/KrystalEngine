#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeDescription.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"

namespace krys::web
{
  bool FontCascadeDescription::UseFixedDefaultSize() const noexcept
  {
    return Families.size() == 1 && Families[0] == css::generic_font_family_names::MonospaceFamily();
  }

  css::KeywordId FontCascadeDescription::KeywordSizeAsIdentifier() const noexcept
  {
    krys_debug_assert(KeywordSize <= 8);
    return KeywordSize ? static_cast<css::KeywordId>(ToUnderlying(css::KeywordId::XxSmall) + KeywordSize - 1)
                       : css::KeywordId::Invalid;
  }

  void FontCascadeDescription::SetKeywordSizeFromIdentifier(css::KeywordId identifier) noexcept
  {
    static_assert(ToUnderlying(css::KeywordId::XxxLarge) - ToUnderlying(css::KeywordId::XxSmall) + 1 == 8);
    if (identifier == css::KeywordId::Invalid)
    {
      KeywordSize = 0;
      return;
    }
    krys_debug_assert(identifier >= css::KeywordId::XxSmall && identifier <= css::KeywordId::XxxLarge);
    KeywordSize = static_cast<uint8>(ToUnderlying(identifier) - ToUnderlying(css::KeywordId::XxSmall) + 1);
  }

  FontSelectionValue FontCascadeDescription::LighterWeight(FontSelectionValue weight) noexcept
  {
    // The table's rows, from the lightest: under 100 stays, under 550 is 100, under 750 is 400, else 700.
    if (weight < FontSelectionValue(100))
    {
      return weight;
    }
    if (weight < FontSelectionValue(550))
    {
      return FontSelectionValue(100);
    }
    return FontSelectionValue(weight < FontSelectionValue(750) ? 400 : 700);
  }

  FontSelectionValue FontCascadeDescription::BolderWeight(FontSelectionValue weight) noexcept
  {
    // The table's rows, from the lightest: under 350 is 400, under 550 is 700, under 900 is 900, else stays.
    if (weight < FontSelectionValue(350))
    {
      return FontSelectionValue(400);
    }
    if (weight < FontSelectionValue(550))
    {
      return FontSelectionValue(700);
    }
    return weight < FontSelectionValue(900) ? FontSelectionValue(900) : weight;
  }

  void FontCascadeDescription::ResolveFontSizeAdjustFromFontIfNeeded(const Font &font) noexcept
  {
    if (!SizeAdjust.ShouldResolveFromFont())
    {
      return;
    }
    // The font's metrics are at its own size, which `@font-face`'s `size-adjust` can make differ from the
    // computed size.
    if (const auto aspect = SizeAdjust.Resolve(font.Instance().Size, font.Metrics()))
    {
      SizeAdjust.Value = *aspect;
    }
  }

  bool FamilyNamesAreEqual(const StringAtom &a, const StringAtom &b) noexcept
  {
    return text::IsASCIICaselessEqual(a.View(), b.View());
  }

  size_t FamilyNameHash(const StringAtom &family) noexcept
  {
    return FastHash<utf8_string> {}(FoldedFamilyName(family.View()));
  }

  utf8_string FoldedFamilyName(utf8_stringview family) noexcept
  {
    return text::ToASCIILower(family);
  }
}
