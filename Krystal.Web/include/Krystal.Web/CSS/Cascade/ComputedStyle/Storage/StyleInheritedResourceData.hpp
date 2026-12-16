#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGMarkerResource.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleInheritedResourceData final : public RefCounted<StyleInheritedResourceData>
  {
  public:
    css::computed::SVGMarkerResource MarkerEnd;
    css::computed::SVGMarkerResource MarkerMid;
    css::computed::SVGMarkerResource MarkerStart;

    KRYS_NODISCARD static Ref<StyleInheritedResourceData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleInheritedResourceData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleInheritedResourceData &) const noexcept;

  private:
    StyleInheritedResourceData() noexcept;

    StyleInheritedResourceData(const StyleInheritedResourceData &other) noexcept;
  };
}
