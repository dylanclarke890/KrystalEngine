#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/SVGPaint.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class FillData final : public RefCounted<FillData>
  {
  public:
    css::computed::SVGPaint Fill;
    css::computed::Opacity FillOpacity;

    KRYS_NODISCARD static Ref<FillData> Create() noexcept;

    KRYS_NODISCARD Ref<FillData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const FillData &) const noexcept;

  private:
    FillData() noexcept;

    FillData(const FillData &other) noexcept;
  };
}
