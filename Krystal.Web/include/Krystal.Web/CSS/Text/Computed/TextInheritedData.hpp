#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Text/Computed/HangingPunctuation.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateCharacter.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitChars.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitLines.hpp"
#include "Krystal.Web/CSS/Text/Computed/Hyphens.hpp"
#include "Krystal.Web/CSS/Text/Computed/LineBreak.hpp"
#include "Krystal.Web/CSS/Text/Computed/OverflowWrap.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlignLast.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextIndent.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextJustify.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSecurity.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapMode.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapStyle.hpp"
#include "Krystal.Web/CSS/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/CSS/Text/Computed/WordBreak.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Text's inherited properties. `letter-spacing` and `word-spacing` are
  /// in `FontData`.
  struct TextInheritedData
  {
    computed::TextAlign TextAlign {InitialTextAlign()};
    computed::TextTransform TextTransform {InitialTextTransform()};
    computed::TextWrapMode TextWrapMode {InitialTextWrapMode()};
    computed::TextWrapStyle TextWrapStyle {InitialTextWrapStyle()};
    computed::WhiteSpaceCollapse WhiteSpaceCollapse {InitialWhiteSpaceCollapse()};
    computed::HangingPunctuation HangingPunctuation {InitialHangingPunctuation()};
    computed::HyphenateCharacter HyphenateCharacter {InitialHyphenateCharacter()};
    computed::HyphenateLimitChars HyphenateLimitChars {InitialHyphenateLimitChars()};
    computed::HyphenateLimitLines HyphenateLimitLines {InitialHyphenateLimitLines()};
    computed::Hyphens Hyphens {InitialHyphens()};
    computed::LineBreak LineBreak {InitialLineBreak()};
    computed::OverflowWrap OverflowWrap {InitialOverflowWrap()};
    computed::TabSize TabSize {InitialTabSize()};
    computed::TextAlignLast TextAlignLast {InitialTextAlignLast()};
    computed::TextIndent TextIndent {InitialTextIndent()};
    computed::TextJustify TextJustify {InitialTextJustify()};
    computed::TextSecurity TextSecurity {InitialTextSecurity()};
    computed::WordBreak WordBreak {InitialWordBreak()};

    KRYS_NODISCARD bool operator==(const TextInheritedData &) const noexcept = default;
  };
}
