#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDasharray.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDashoffset.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/SVGPaint.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleStrokeData final : public RefCounted<StyleStrokeData>
  {
  public:
    css::computed::SVGPaint Stroke;
    css::computed::StrokeDasharray StrokeDashArray;
    css::computed::StrokeDashoffset StrokeDashOffset;
    css::computed::Opacity StrokeOpacity;

    KRYS_NODISCARD static Ref<StyleStrokeData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleStrokeData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleStrokeData &) const noexcept;

  private:
    StyleStrokeData() noexcept;

    StyleStrokeData(const StyleStrokeData &other) noexcept;
  };
}
