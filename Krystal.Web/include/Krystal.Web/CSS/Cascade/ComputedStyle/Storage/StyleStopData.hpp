#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleStopData final : public RefCounted<StyleStopData>
  {
  public:
    css::computed::Color StopColor;
    css::computed::Opacity StopOpacity;

    KRYS_NODISCARD static Ref<StyleStopData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleStopData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleStopData &) const noexcept;

  private:
    StyleStopData() noexcept;

    StyleStopData(const StyleStopData &other) noexcept;
  };
}
