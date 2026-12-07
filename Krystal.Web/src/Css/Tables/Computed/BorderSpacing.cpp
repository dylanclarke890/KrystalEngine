#include "Krystal.Web/Css/Tables/Computed/BorderSpacing.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSpecifiedConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::BorderSpacing SpecifiedConversion<css::computed::BorderSpacing>::operator()(
    BuilderState &state, const css::specified::BorderSpacing &value) noexcept
  {
    return {ConvertToStyle(value.Width(), state), ConvertToStyle(value.Height(), state)};
  }
}
