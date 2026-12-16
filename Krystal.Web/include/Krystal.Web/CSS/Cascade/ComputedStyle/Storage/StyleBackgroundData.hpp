#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/UI/Computed/OutlineStyle.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleBackgroundData final : public RefCounted<StyleBackgroundData>
  {
  public:
    struct OutlineValues
    {
      css::computed::Color OutlineColor;
      css::computed::Length<> OutlineOffset;
      uint8 OutlineStyle : EnumBitWidth<css::computed::OutlineStyle>;
      css::computed::LineWidth OutlineWidth;

      KRYS_NODISCARD bool operator==(const OutlineValues &) const noexcept = default;
    };

    css::computed::Color BackgroundColor;
    css::computed::BackgroundLayers Background;
    OutlineValues Outline;

    KRYS_NODISCARD static Ref<StyleBackgroundData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleBackgroundData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleBackgroundData &) const noexcept;

  private:
    StyleBackgroundData() noexcept;

    StyleBackgroundData(const StyleBackgroundData &other) noexcept;
  };
}
