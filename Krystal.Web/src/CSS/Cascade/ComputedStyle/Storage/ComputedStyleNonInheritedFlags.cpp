#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/ComputedStyleNonInheritedFlags.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  ComputedStyleNonInheritedFlags::ComputedStyleNonInheritedFlags() noexcept
      : EffectiveDisplay(ToUnderlying(css::computed::InitialDisplay())),
        Clear(ToUnderlying(css::computed::InitialClear())),
        Floating(ToUnderlying(css::computed::InitialFloating())),
        Position(ToUnderlying(css::computed::InitialPosition())),
        TextDecorationLine(css::computed::InitialTextDecorationLine().ToRaw()),
        UnicodeBidi(ToUnderlying(css::computed::InitialUnicodeBidi())),
        OverflowX(ToUnderlying(css::computed::InitialOverflowX())),
        OverflowY(ToUnderlying(css::computed::InitialOverflowY())),
        OriginalDisplay(ToUnderlying(css::computed::InitialDisplay())), UsesViewportUnits(false),
        UsesContainerUnits(false), UsesTreeCountingFunctions(false), HasExplicitlyInheritedProperties(false),
        DisallowsInheritanceFastPath(false), EmptyState(false), FirstChildState(false), LastChildState(false),
        IsLink(false), PseudoElementType(0), PseudoBits(0)
  {
  }

  void
    ComputedStyleNonInheritedFlags::CopyNonInheritedFrom(const ComputedStyleNonInheritedFlags &other) noexcept
  {
    EffectiveDisplay = other.EffectiveDisplay;
    Clear = other.Clear;
    Floating = other.Floating;
    Position = other.Position;
    TextDecorationLine = other.TextDecorationLine;
    UnicodeBidi = other.UnicodeBidi;
    OverflowX = other.OverflowX;
    OverflowY = other.OverflowY;
    OriginalDisplay = other.OriginalDisplay;
    UsesViewportUnits = other.UsesViewportUnits;
    UsesContainerUnits = other.UsesContainerUnits;
    UsesTreeCountingFunctions = other.UsesTreeCountingFunctions;
    HasExplicitlyInheritedProperties = other.HasExplicitlyInheritedProperties;
    DisallowsInheritanceFastPath = other.DisallowsInheritanceFastPath;
  }
}
