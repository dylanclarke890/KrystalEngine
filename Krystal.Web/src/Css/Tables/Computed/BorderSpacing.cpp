#include "Krystal.Web/Css/Tables/Computed/BorderSpacing.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"

namespace krys::web::css
{
  computed::BorderSpacing
    ToComputed<computed::BorderSpacing>::operator()(const specified::BorderSpacing &value,
                                                    const style::BuilderState &state) noexcept
  {
    return {ConvertToComputed(value.Width(), state), ConvertToComputed(value.Height(), state)};
  }
}
