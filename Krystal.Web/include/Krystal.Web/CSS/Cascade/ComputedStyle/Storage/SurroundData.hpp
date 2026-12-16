#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderSide.hpp"
#include "Krystal.Web/CSS/Borders/Computed/CornerShapeValue.hpp"
#include "Krystal.Web/CSS/Box/Computed/Margin.hpp"
#include "Krystal.Web/CSS/Box/Computed/Padding.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/BorderImageData.hpp"
#include "Krystal.Web/CSS/Position/Computed/Inset.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class SurroundData final : public RefCounted<SurroundData>
  {
  public:
    // Whether these properties were set explicitly, here to pack against the reference count.
    bool HasExplicitlySetBorderBottomLeftRadius : 1;
    bool HasExplicitlySetBorderBottomRightRadius : 1;
    bool HasExplicitlySetBorderTopLeftRadius : 1;
    bool HasExplicitlySetBorderTopRightRadius : 1;

    DataRef<BorderImageData> BorderImage;
    css::computed::BorderSide BorderBottom;
    css::computed::BorderRadius BorderRadii;
    css::computed::BorderSide BorderLeft;
    css::computed::BorderSide BorderRight;
    css::computed::BorderSide BorderTop;
    css::computed::InsetBox Inset;
    RectCorners<css::computed::CornerShapeValue> CornerShapes;
    css::computed::MarginBox Margin;
    css::computed::PaddingBox Padding;

    KRYS_NODISCARD static Ref<SurroundData> Create() noexcept;

    KRYS_NODISCARD Ref<SurroundData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const SurroundData &) const noexcept;

  private:
    SurroundData() noexcept;

    SurroundData(const SurroundData &other) noexcept;
  };
}
