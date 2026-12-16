#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/ComputedStyleInheritedFlags.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  ComputedStyleInheritedFlags::ComputedStyleInheritedFlags() noexcept
      : BorderCollapse(ToUnderlying(css::computed::InitialBorderCollapse())),
        CaptionSide(ToUnderlying(css::computed::InitialCaptionSide())),
        EmptyCells(ToUnderlying(css::computed::InitialEmptyCells())),
        ListStylePosition(ToUnderlying(css::computed::InitialListStylePosition())),
        PointerEvents(ToUnderlying(css::computed::InitialPointerEvents())),
        PrintColorAdjust(ToUnderlying(css::computed::InitialPrintColorAdjust())),
        TextAlign(ToUnderlying(css::computed::InitialTextAlign())),
        TextTransform(css::computed::InitialTextTransform().ToRaw()),
        TextWrapMode(ToUnderlying(css::computed::InitialTextWrapMode())),
        TextWrapStyle(ToUnderlying(css::computed::InitialTextWrapStyle())),
        Visibility(ToUnderlying(css::computed::InitialVisibility())),
        WhiteSpaceCollapse(ToUnderlying(css::computed::InitialWhiteSpaceCollapse())),
        TextDecorationLineInEffect(css::computed::InitialTextDecorationLineInEffect().ToRaw()),
        HasExplicitlySetColor(false),
        WritingMode(css::computed::InitialWritingMode(), css::computed::InitialDirection(),
                    css::computed::InitialTextOrientation()),
        CursorType(ToUnderlying(css::computed::InitialCursor().Predefined))
  {
  }
}
