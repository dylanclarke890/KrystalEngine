#include "Krystal.Web/Css/Tables/Computed/BorderSpacing.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"

namespace krys::web::css::traits
{
  computed::BorderSpacing
    ToComputed<computed::BorderSpacing>::operator()(const specified::BorderSpacing &value,
                                                    const style::BuilderState &state) noexcept
  {
    return {css::ToComputed(value->Width(), state), css::ToComputed(value->Height(), state)};
  }
}
