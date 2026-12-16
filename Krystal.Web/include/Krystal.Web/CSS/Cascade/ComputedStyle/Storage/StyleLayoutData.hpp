#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGCenterCoordinateComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGCoordinateComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGPathData.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGRadius.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGRadiusComponent.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleLayoutData final : public RefCounted<StyleLayoutData>
  {
  public:
    css::computed::SVGCenterCoordinateComponent Cx;
    css::computed::SVGCenterCoordinateComponent Cy;
    css::computed::SVGPathData D;
    css::computed::SVGRadius R;
    css::computed::SVGRadiusComponent Rx;
    css::computed::SVGRadiusComponent Ry;
    css::computed::SVGCoordinateComponent X;
    css::computed::SVGCoordinateComponent Y;

    KRYS_NODISCARD static Ref<StyleLayoutData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleLayoutData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleLayoutData &) const noexcept;

  private:
    StyleLayoutData() noexcept;

    StyleLayoutData(const StyleLayoutData &other) noexcept;
  };
}
