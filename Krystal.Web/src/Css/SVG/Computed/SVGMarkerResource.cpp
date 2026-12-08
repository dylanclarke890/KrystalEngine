#include "Krystal.Web/Css/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGMarkerResource.hpp"

namespace krys::web::css
{
  computed::SVGMarkerResource
    traits::ToComputed<computed::SVGMarkerResource>::operator()(const specified::SVGMarkerResource &value,
                                                                const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](const keywords::None &keyword) -> computed::SVGMarkerResource { return keyword; },
      [&](const specified::Url &url) -> computed::SVGMarkerResource
      { return css::ToComputed<computed::Url>(url, state); });
  }
}
