#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/ZIndex.hpp"
#include "Krystal.Web/CSS/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MaximumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class BoxData final : public RefCounted<BoxData>
  {
  public:
    uint8 BoxDecorationBreak : EnumBitWidth<css::computed::BoxDecorationBreak>;
    uint8 BoxSizing : EnumBitWidth<css::computed::BoxSizing>;
    css::computed::VerticalAlign VerticalAlign;
    css::computed::ZIndex SpecifiedZIndex;
    css::computed::PreferredSize Height;
    css::computed::MaximumSize MaxHeight;
    css::computed::MaximumSize MaxWidth;
    css::computed::MinimumSize MinHeight;
    css::computed::MinimumSize MinWidth;
    css::computed::PreferredSize Width;

    // Not properties.
    css::computed::ZIndex UsedZIndex;

    KRYS_NODISCARD static Ref<BoxData> Create() noexcept;

    KRYS_NODISCARD Ref<BoxData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const BoxData &) const noexcept;

  private:
    BoxData() noexcept;

    BoxData(const BoxData &other) noexcept;
  };
}
