#include "Krystal.Web/CSS/UI/Used/NativeAppearance.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"

namespace krys::web::css::used
{
  bool ReplacesNativeAppearance(PropertyId property, const Element &element) noexcept
  {
    return DisablesNativeAppearance(property) && RenderTheme::HasAppearanceForElementTypeFromUAStyle(element);
  }
}
