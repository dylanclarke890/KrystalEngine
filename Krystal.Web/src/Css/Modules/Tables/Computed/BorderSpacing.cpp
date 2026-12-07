#include "Krystal.Web/Css/Modules/Tables/Computed/BorderSpacing.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::BorderSpacing SpecifiedConversion<css::computed::BorderSpacing>::operator()(
    BuilderState &state, const css::specified::BorderSpacing &value) noexcept
  {
    return {ConvertToStyle(value.Width(), state), ConvertToStyle(value.Height(), state)};
  }
}
