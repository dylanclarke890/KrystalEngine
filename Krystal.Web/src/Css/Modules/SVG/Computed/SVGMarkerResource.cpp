#include "Krystal.Web/Css/Modules/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGMarkerResource.hpp"

namespace krys::web::style
{
  css::computed::SVGMarkerResource
    CSSValueConversion<css::computed::SVGMarkerResource>::operator()(BuilderState &state,
                                                                     const css::Value &value) noexcept
  {
    return krys::SwitchOn(
      Downcast<css::TypedValue<css::specified::SVGMarkerResource>>(value).Get().Value,
      [](const css::keywords::None &keyword) -> css::computed::SVGMarkerResource { return keyword; },
      [&](const css::specified::Url &url) -> css::computed::SVGMarkerResource
      { return ConvertToStyle(url, state); });
  }
}
