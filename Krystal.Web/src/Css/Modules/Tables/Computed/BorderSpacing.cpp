#include "Krystal.Web/Css/Modules/Tables/Computed/BorderSpacing.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::BorderSpacing
    CSSValueConversion<css::computed::BorderSpacing>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    auto pair = RequiredPairDowncast<css::PrimitiveValue>(state, value);
    if (!pair)
    {
      return {0_css_px, 0_css_px};
    }

    return {ConvertCSSValueToStyle<css::computed::BorderSpacingLength>(state, *pair->first),
            ConvertCSSValueToStyle<css::computed::BorderSpacingLength>(state, *pair->second)};
  }
}
