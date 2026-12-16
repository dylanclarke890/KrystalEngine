#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Float.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionType.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"

namespace krys::web
{
  /// @brief The computed properties that aren't inherited that fit in a few bits, stored in the style itself.
  struct ComputedStyleNonInheritedFlags
  {
    uint8 EffectiveDisplay : EnumBitWidth<css::computed::Display>;
    uint8 Clear : EnumBitWidth<css::computed::Clear>;
    uint8 Floating : EnumBitWidth<css::computed::Float>;
    uint8 Position : EnumBitWidth<css::computed::PositionType>;
    css::computed::TextDecorationLine::RawType TextDecorationLine;
    uint8 UnicodeBidi : EnumBitWidth<css::computed::UnicodeBidi>;
    uint8 OverflowX : EnumBitWidth<css::computed::Overflow>;
    uint8 OverflowY : EnumBitWidth<css::computed::Overflow>;

    // Not properties.
    uint8 OriginalDisplay : EnumBitWidth<css::computed::Display>;
    bool UsesViewportUnits : 1;
    bool UsesContainerUnits : 1;
    bool UsesTreeCountingFunctions : 1;
    bool HasExplicitlyInheritedProperties : 1;
    bool DisallowsInheritanceFastPath : 1;
    bool EmptyState : 1;
    bool FirstChildState : 1;
    bool LastChildState : 1;
    bool IsLink : 1;
    uint8 PseudoElementType : EnumBitWidth<css::PseudoElementType> + 1;
    uint16 PseudoBits : ToUnderlying(MaxEnumValue(css::PseudoElementType {})) + 1;

    /// @brief Initial values, and no state.
    ComputedStyleNonInheritedFlags() noexcept;

    KRYS_NODISCARD bool operator==(const ComputedStyleNonInheritedFlags &) const noexcept = default;

    /// @brief Copies the style of @p other, leaving the state of the element.
    void CopyNonInheritedFrom(const ComputedStyleNonInheritedFlags &other) noexcept;
  };
}
