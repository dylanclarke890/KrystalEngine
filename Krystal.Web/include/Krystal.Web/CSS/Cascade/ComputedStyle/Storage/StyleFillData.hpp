#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/SVGPaint.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleFillData final : public RefCounted<StyleFillData>
  {
  public:
    css::computed::SVGPaint Fill;
    css::computed::Opacity FillOpacity;

    KRYS_NODISCARD static Ref<StyleFillData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleFillData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleFillData &) const noexcept;

  private:
    StyleFillData() noexcept;

    StyleFillData(const StyleFillData &other) noexcept;
  };
}
