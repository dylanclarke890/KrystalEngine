#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StopData final : public RefCounted<StopData>
  {
  public:
    css::computed::Color StopColor;
    css::computed::Opacity StopOpacity;

    KRYS_NODISCARD static Ref<StopData> Create() noexcept;

    KRYS_NODISCARD Ref<StopData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StopData &) const noexcept;

  private:
    StopData() noexcept;

    StopData(const StopData &other) noexcept;
  };
}
