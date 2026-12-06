#include "Krystal.Web/Css/Modules/Tables/Computed/BorderSpacing.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Tables/Specified/BorderSpacing.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::BorderSpacing
    CSSValueConversion<css::computed::BorderSpacing>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    const auto *spacing = RequiredDowncast<css::TypedValue<css::specified::BorderSpacing>>(state, value);
    if (!spacing)
    {
      return {0_css_px, 0_css_px};
    }
    return {ConvertToStyle(spacing->Get().Width(), state), ConvertToStyle(spacing->Get().Height(), state)};
  }

  Ref<css::Value> CSSValueCreation<css::computed::BorderSpacing>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::BorderSpacing &value) noexcept
  {
    return css::TypedValue<css::specified::BorderSpacing>::Create(css::specified::BorderSpacing {
      ConvertToCSS(value.Width(), style), ConvertToCSS(value.Height(), style)});
  }
}
