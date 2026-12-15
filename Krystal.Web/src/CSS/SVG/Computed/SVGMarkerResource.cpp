#include "Krystal.Web/CSS/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/SVG/Specified/SVGMarkerResource.hpp"

namespace krys::web::css::traits
{
  computed::SVGMarkerResource
    ToComputed<computed::SVGMarkerResource>::operator()(const specified::SVGMarkerResource &value,
                                                        const StyleBuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value, [](const keywords::None &keyword) -> computed::SVGMarkerResource { return keyword; },
      [&](const specified::Url &url) -> computed::SVGMarkerResource
      { return css::ToComputed<computed::Url>(url, state); });
  }
}
