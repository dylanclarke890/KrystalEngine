#include "Krystal.Web/Css/Text/Used/HyphenateCharacter.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"

namespace krys::web::css::used
{
  const CSSOMStringAtom &HyphenateCharacter(const ComputedStyle &style) noexcept
  {
    krys_debug_assert(style.Hyphens() != computed::Hyphens::None);
    return krys::SwitchOn(
      style.HyphenateCharacter(),
      [&](const keywords::Auto &) -> const CSSOMStringAtom &
      {
        // FIXME: This should depend on the language.
        static const NeverDestroyed<const CSSOMStringAtom> hyphenMinus {u8"-"};
        static const NeverDestroyed<const CSSOMStringAtom> hyphen {u8"\u2010"};
        return style.GetFontCascade().PrimaryFont()->GlyphForCharacter(U'\u2010') ? *hyphen : *hyphenMinus;
      },
      [](const CSSOMStringAtom &string) -> const CSSOMStringAtom & { return string; });
  }
}
