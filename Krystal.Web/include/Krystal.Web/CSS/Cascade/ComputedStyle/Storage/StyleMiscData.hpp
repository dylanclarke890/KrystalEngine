#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/Inline/Computed/BaselineShift.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleMiscData final : public RefCounted<StyleMiscData>
  {
  public:
    css::computed::BaselineShift BaselineShift;
    css::computed::Color FloodColor;
    css::computed::Opacity FloodOpacity;
    css::computed::Color LightingColor;

    KRYS_NODISCARD static Ref<StyleMiscData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleMiscData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleMiscData &) const noexcept;

  private:
    StyleMiscData() noexcept;

    StyleMiscData(const StyleMiscData &other) noexcept;
  };
}
