#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/Inline/Computed/BaselineShift.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class MiscData final : public RefCounted<MiscData>
  {
  public:
    css::computed::BaselineShift BaselineShift;
    css::computed::Color FloodColor;
    css::computed::Opacity FloodOpacity;
    css::computed::Color LightingColor;

    KRYS_NODISCARD static Ref<MiscData> Create() noexcept;

    KRYS_NODISCARD Ref<MiscData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const MiscData &) const noexcept;

  private:
    MiscData() noexcept;

    MiscData(const MiscData &other) noexcept;
  };
}
