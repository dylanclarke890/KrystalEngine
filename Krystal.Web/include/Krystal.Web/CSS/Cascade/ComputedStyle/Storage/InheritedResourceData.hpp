#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGMarkerResource.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class InheritedResourceData final : public RefCounted<InheritedResourceData>
  {
  public:
    css::computed::SVGMarkerResource MarkerEnd;
    css::computed::SVGMarkerResource MarkerMid;
    css::computed::SVGMarkerResource MarkerStart;

    KRYS_NODISCARD static Ref<InheritedResourceData> Create() noexcept;

    KRYS_NODISCARD Ref<InheritedResourceData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const InheritedResourceData &) const noexcept;

  private:
    InheritedResourceData() noexcept;

    InheritedResourceData(const InheritedResourceData &other) noexcept;
  };
}
