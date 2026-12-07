#include "Krystal.Web/Css/Modules/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGMarkerResource.hpp"

namespace krys::web::style
{
  css::computed::SVGMarkerResource SpecifiedConversion<css::computed::SVGMarkerResource>::operator()(
    BuilderState &state, const css::specified::SVGMarkerResource &value) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](const css::keywords::None &keyword) -> css::computed::SVGMarkerResource
      { return keyword; }, [&](const css::specified::Url &url) -> css::computed::SVGMarkerResource
      { return ConvertToStyle(url, state); });
  }
}
