#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/PrintColorAdjust.hpp"
#include "Krystal.Web/CSS/Display/Computed/Visibility.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStylePosition.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderCollapse.hpp"
#include "Krystal.Web/CSS/Tables/Computed/CaptionSide.hpp"
#include "Krystal.Web/CSS/Tables/Computed/EmptyCells.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapMode.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextWrapStyle.hpp"
#include "Krystal.Web/CSS/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/UI/Computed/CursorType.hpp"
#include "Krystal.Web/CSS/UI/Computed/PointerEvents.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  /// @brief The computed properties that are inherited that fit in a few bits, stored in the style itself.
  struct ComputedStyleInheritedFlags
  {
    uint8 BorderCollapse : EnumBitWidth<css::computed::BorderCollapse>;
    uint8 CaptionSide : EnumBitWidth<css::computed::CaptionSide>;
    uint8 EmptyCells : EnumBitWidth<css::computed::EmptyCells>;
    uint8 ListStylePosition : EnumBitWidth<css::computed::ListStylePosition>;
    uint8 PointerEvents : EnumBitWidth<css::computed::PointerEvents>;
    uint8 PrintColorAdjust : EnumBitWidth<css::computed::PrintColorAdjust>;
    uint8 TextAlign : EnumBitWidth<css::computed::TextAlign>;
    css::computed::TextTransform::RawType TextTransform;
    uint8 TextWrapMode : EnumBitWidth<css::computed::TextWrapMode>;
    uint8 TextWrapStyle : EnumBitWidth<css::computed::TextWrapStyle>;
    uint8 Visibility : EnumBitWidth<css::computed::Visibility>;
    uint8 WhiteSpaceCollapse : EnumBitWidth<css::computed::WhiteSpaceCollapse>;
    css::computed::TextDecorationLine::RawType TextDecorationLineInEffect;
    bool HasExplicitlySetColor : 1;

    // Not properties.
    WritingMode WritingMode;
    uint8 CursorType : EnumBitWidth<css::computed::CursorType>;

    /// @brief Initial values, and no state.
    ComputedStyleInheritedFlags() noexcept;

    KRYS_NODISCARD bool operator==(const ComputedStyleInheritedFlags &) const noexcept = default;
  };
}
