#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"

namespace krys::web::css::computed
{
  struct NonInheritedFlags
  {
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

    NonInheritedFlags() noexcept;

    KRYS_NODISCARD bool operator==(const NonInheritedFlags &) const noexcept = default;

    void CopyNonInheritedFrom(const NonInheritedFlags &other) noexcept;
  };
}
