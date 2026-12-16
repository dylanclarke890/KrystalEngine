#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedFlags.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  NonInheritedFlags::NonInheritedFlags() noexcept
      : TextDecorationLine(css::computed::InitialTextDecorationLine().ToRaw()),
        UnicodeBidi(ToUnderlying(css::computed::InitialUnicodeBidi())), UsesViewportUnits(false),
        UsesContainerUnits(false), UsesTreeCountingFunctions(false), HasExplicitlyInheritedProperties(false),
        DisallowsInheritanceFastPath(false), EmptyState(false), FirstChildState(false), LastChildState(false),
        IsLink(false), PseudoElementType(0), PseudoBits(0)
  {
  }

  void NonInheritedFlags::CopyNonInheritedFrom(const NonInheritedFlags &other) noexcept
  {
    TextDecorationLine = other.TextDecorationLine;
    UnicodeBidi = other.UnicodeBidi;
    UsesViewportUnits = other.UsesViewportUnits;
    UsesContainerUnits = other.UsesContainerUnits;
    UsesTreeCountingFunctions = other.UsesTreeCountingFunctions;
    HasExplicitlyInheritedProperties = other.HasExplicitlyInheritedProperties;
    DisallowsInheritanceFastPath = other.DisallowsInheritanceFastPath;
  }
}
