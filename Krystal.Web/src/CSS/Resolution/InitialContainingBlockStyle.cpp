#include "Krystal.Web/CSS/Resolution/InitialContainingBlockStyle.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/SVG/SVGDocument.hpp"

namespace krys::web::css
{
  namespace
  {
    /// @brief The default font: the standard family at `medium`, in the document's language.
    FontCascadeDescription InitialFontDescription(const Document &document,
                                                  ComputedStyle &style) noexcept
    {
      FontCascadeDescription description;
      description.Locale = FontLocale {StringAtom(document.ContentLanguage())};
      description.Families[0] = generic_font_family_names::StandardFamily();
      description.SetKeywordSizeFromIdentifier(KeywordId::Medium);

      auto size = FontSizeForKeyword(KeywordId::Medium, false, document);
      description.SpecifiedSize = size;
      auto computedSize = ComputedFontSizeFromSpecifiedSize(size, description.IsAbsoluteSize,
                                                            Is<SVGDocument>(document), style, document);
      description.SetComputedSize(computedSize.Size, computedSize.UsedZoomFactor);

      auto [fontOrientation, glyphOrientation] = style.FontAndGlyphOrientation();
      description.Orientation = fontOrientation;
      description.NonCJKOrientation = glyphOrientation;
      return description;
    }
  }

  ComputedStyle InitialContainingBlockStyleFor(const Document &document) noexcept
  {
    auto style = ComputedStyle::Create();
    style.SetDisplay(computed::Display::Block);
    style.SetDeviceScaleFactor(document.DeviceScaleFactor());
    if (auto *frame = document.Frame())
    {
      // Page zoom doesn't apply when printing.
      style.SetZoom(document.Printing() ? 1 : frame->PageZoomFactor());
      style.SetPageScaleTransform(frame->FrameScaleFactor());
    }
    // A document in design mode is editable throughout; this also stops editability being inherited from the
    // frame's owner.
    style.SetUserModify(document.InDesignMode() ? computed::UserModify::ReadWrite
                                                : computed::UserModify::ReadOnly);

    // The font cascade is given the document's font selector, so it finds web fonts.
    FontCascade fontCascade {InitialFontDescription(document, style), style.GetFontCascade()};
    fontCascade.Update(ShareRefPtr<FontSelector>(&document.GetFontSelector()));
    style.SetFontCascade(krys::move(fontCascade));
    return style;
  }
}
